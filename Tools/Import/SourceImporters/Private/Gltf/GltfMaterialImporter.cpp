// Imports glTF material properties and texture sources.

#include "Gltf/GltfImporter.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Files/FileUtils.h"
#include "Core/Public/Hash/FnvHash.h"
#include "SourceImporters/Public/SourceSceneImporter.h"
#include "SourceTexturePathResolver.h"

#include <cgltf.h>

#include <algorithm>
#include <format>
#include <initializer_list>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <utility>

// Optional effects such as iridescence use the core PBR fallback. Required extensions are checked on load.
static void ValidateFeatureSupport(const cgltf_material& material)
{
	const std::pair<cgltf_bool, std::string_view> unsupportedFeatures[] = {
		{material.has_pbr_specular_glossiness, "KHR_materials_pbrSpecularGlossiness"},
		{material.unlit, "KHR_materials_unlit"},
		{material.has_dispersion, "KHR_materials_dispersion"}};
	for (const auto& [bAuthored, name] : unsupportedFeatures)
	{
		if (bAuthored)
		{
			throw Diagnostics::Error(std::format("unsupported feature {}", name));
		}
	}
}

static AlphaMode ReadAlphaMode(cgltf_alpha_mode mode) noexcept
{
	switch (mode)
	{
		case cgltf_alpha_mode_mask:
			return AlphaMode::Mask;
		case cgltf_alpha_mode_blend:
			return AlphaMode::Blend;
		default:
			return AlphaMode::Opaque;
	}
}

static std::string ReadImagePath(const cgltf_texture_view& view)
{
	const bool bSupportedEncoding = !view.texture->has_basisu && !view.texture->has_webp;
	const bool bExternalImage = view.texture->image && view.texture->image->uri;
	if (!bSupportedEncoding || !bExternalImage)
	{
		throw Diagnostics::Error("unsupported image reference or texture encoding");
	}
	std::string path = view.texture->image->uri;
	path.resize(cgltf_decode_uri(path.data()));
	return path;
}

// KHR_materials_specular scales the reflectance that follows from the index of refraction. The engine keeps that
// reflectance as one number per material.
static float ReadReflectanceScale(const cgltf_specular& specular, const std::filesystem::path& sourceDirectory)
{
	const std::span<const cgltf_float, 3> color(specular.specular_color_factor);
	const bool bNeutral = color[0] == color[1] && color[1] == color[2];
	const bool bFullStrength = specular.specular_factor == 1.0f && !specular.specular_texture.texture;
	if (!bNeutral || !bFullStrength)
	{
		throw Diagnostics::Error("unsupported KHR_materials_specular strength or tint");
	}
	if (!specular.specular_color_texture.texture)
	{
		return color[0];
	}
	// NVIDIA's RTXPT Kitchen names these maps but ships without them. A factor means nothing without the map it scales, and
	// the RTXPT loader ignores the extension as well (Donut, GltfImporter.cpp).
	const std::string mapPath = ReadImagePath(specular.specular_color_texture);
	if (FindSourceTexture(sourceDirectory, mapPath))
	{
		throw Diagnostics::Error("unsupported KHR_materials_specular map");
	}
	return 1.0f;
}

// Light that passes the surface: straight or refracted through glass, scattered through a leaf, absorbed inside a body.
static void ApplyTransmission(const cgltf_material& material, bool bBoundsVolume, MaterialProperties& properties)
{
	if (material.has_transmission)
	{
		properties.transmission = material.transmission.transmission_factor;
	}
	if (material.has_diffuse_transmission)
	{
		if (material.diffuse_transmission.diffuse_transmission_texture.texture)
		{
			throw Diagnostics::Error("unsupported KHR_materials_diffuse_transmission map");
		}
		// The light that passes a leaf takes its base color here, not the color the extension can give it.
		properties.diffuseTransmission = material.diffuse_transmission.diffuse_transmission_factor;
	}
	if (bBoundsVolume)
	{
		if (!(material.volume.attenuation_distance > 0.0f))
		{
			throw Diagnostics::Error("KHR_materials_volume attenuationDistance must be positive");
		}
		properties.bThinWalled = false;
		properties.attenuationColor = DirectX::XMFLOAT3(material.volume.attenuation_color);
		properties.attenuationDistance = material.volume.attenuation_distance;
	}
}

static void ApplyMaterialProperties(const cgltf_material& material, const std::filesystem::path& sourceDirectory, MaterialProperties& properties)
{
	const float strength = material.has_emissive_strength ? material.emissive_strength.emissive_strength : 1.0f;
	properties.emissiveColor = {material.emissive_factor[0] * strength, material.emissive_factor[1] * strength, material.emissive_factor[2] * strength};
	properties.alphaMode = ReadAlphaMode(material.alpha_mode);
	properties.alphaCutoff = material.alpha_cutoff;
	properties.bDoubleSided = material.double_sided != 0;
	// cgltf fills the glTF defaults when the material omits pbrMetallicRoughness.
	const auto& pbr = material.pbr_metallic_roughness;
	properties.baseColor = DirectX::XMFLOAT4(pbr.base_color_factor);
	properties.metallic = pbr.metallic_factor;
	properties.roughness = pbr.roughness_factor;
	if (material.has_ior)
	{
		properties.f0 = ReflectanceFromIor(material.ior.ior);
	}
	// Rays measure the thickness themselves, so only whether there is one matters (KHR_materials_volume).
	const bool bBoundsVolume = material.has_volume && material.volume.thickness_factor > 0.0f;
	if (material.has_specular)
	{
		const float scale = ReadReflectanceScale(material.specular, sourceDirectory);
		// The reflectance of a solid body also states how far it bends light, which this scale must not change.
		if (bBoundsVolume && scale != 1.0f)
		{
			throw Diagnostics::Error("unsupported KHR_materials_specular strength on a material with a volume");
		}
		properties.f0 = (std::min) (properties.f0 * scale, 1.0f);
	}
	ApplyTransmission(material, bBoundsVolume, properties);
}

static TextureAddressMode ReadAddressMode(cgltf_wrap_mode wrap) noexcept
{
	switch (wrap)
	{
		case cgltf_wrap_mode_clamp_to_edge:
			return TextureAddressMode::ClampToEdge;
		case cgltf_wrap_mode_mirrored_repeat:
			return TextureAddressMode::MirroredRepeat;
		default:
			return TextureAddressMode::Repeat;
	}
}

static TextureCoordinateMapping ReadTextureMapping(const cgltf_texture_view& view)
{
	const auto coordinateSet = view.has_transform && view.transform.has_texcoord ? view.transform.texcoord : view.texcoord;
	if (coordinateSet != 0)
	{
		throw Diagnostics::Error("texture coordinate sets other than 0 are unsupported");
	}

	TextureCoordinateMapping mapping;
	mapping.Strength = view.scale;
	if (view.has_transform)
	{
		mapping.Offset = {view.transform.offset[0], view.transform.offset[1]};
		mapping.Scale = {view.transform.scale[0], view.transform.scale[1]};
		mapping.Rotation = view.transform.rotation;
	}
	if (const cgltf_sampler* sampler = view.texture->sampler)
	{
		mapping.AddressU = ReadAddressMode(sampler->wrap_s);
		mapping.AddressV = ReadAddressMode(sampler->wrap_t);
	}
	return mapping;
}

static std::filesystem::path ResolveImage(const cgltf_texture_view& view, const std::filesystem::path& directory)
{
	const cgltf_image* image = view.texture->image;
	if (!image || !image->buffer_view)
	{
		return ResolveSourceTexturePath(directory, ReadImagePath(view));
	}
	const std::string_view mime = image->mime_type ? image->mime_type : "";
	if (mime != "image/png" && mime != "image/jpeg")
	{
		throw Diagnostics::Error("Unsupported embedded glTF image encoding.");
	}

	const auto* data = cgltf_buffer_view_data(image->buffer_view);
	const auto size = image->buffer_view->size;
	if (!data || !size)
	{
		throw Diagnostics::Error("Missing embedded glTF image data.");
	}
	const auto name = std::format("{:016x}.{}", Hash::Fnv1a64(data, size), mime == "image/png" ? "png" : "jpg");
	const auto path = EmbeddedImageDirectory() / name;
	const std::string_view bytes(reinterpret_cast<const char*>(data), size);
	if (!std::filesystem::is_regular_file(path) || Files::ReadFileText(path) != bytes)
	{
		Files::WriteFileTextAtomic(path, bytes);
	}
	return path;
}

static void AssignTexture(
	const cgltf_texture_view& view,
	const std::filesystem::path& sourceDirectory,
	ImportedMaterial& material,
	std::initializer_list<std::pair<TextureGroup, TextureChannelMask>> destinations)
{
	if (!view.texture)
	{
		return;
	}
	const auto mapping = ReadTextureMapping(view);
	const auto path = ResolveImage(view, sourceDirectory);
	for (const auto& [group, channelMask] : destinations)
	{
		material.textureSources.push_back({group, path, channelMask, mapping});
	}
}

static void ApplyMaterialTextures(const cgltf_material& source, const std::filesystem::path& directory, ImportedMaterial& material)
{
	using enum TextureChannelMask;
	// cgltf leaves absent texture views empty, including the whole metallic-roughness block.
	const auto& pbr = source.pbr_metallic_roughness;
	AssignTexture(pbr.base_color_texture, directory, material, {{TextureGroup::Diffuse, Rgba}});
	AssignTexture(source.normal_texture, directory, material, {{TextureGroup::NormalMap, Rgba}});
	AssignTexture(source.occlusion_texture, directory, material, {{TextureGroup::AmbientOcclusion, Red}});
	AssignTexture(source.emissive_texture, directory, material, {{TextureGroup::Emissive, Rgba}});
	AssignTexture(pbr.metallic_roughness_texture, directory, material, {{TextureGroup::Roughness, Green}, {TextureGroup::Metallic, Blue}});
	AssignTexture(source.transmission.transmission_texture, directory, material, {{TextureGroup::Transmission, Red}});
}

void ImportGltfMaterials(const cgltf_data& data, const std::filesystem::path& sourceDirectory, ImportedScene& importedScene)
{
	for (const cgltf_material& source : std::span(data.materials, data.materials_count))
	{
		auto& material = importedScene.materials.emplace_back();
		material.name = source.name ? source.name : "";
		try
		{
			ValidateFeatureSupport(source);
			ApplyMaterialProperties(source, sourceDirectory, material.properties);
			ApplyMaterialTextures(source, sourceDirectory, material);
		}
		catch (const Diagnostics::Error& error)
		{
			throw Diagnostics::Error(std::format("glTF material {}: {}.", importedScene.materials.size() - 1, error.what()));
		}
	}
}
