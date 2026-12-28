// Imports glTF material properties and texture sources.

#include "Gltf/GltfImporter.h"

#include "Core/Public/Diagnostics/Error.h"
#include "SourceTexturePathResolver.h"

#include <cgltf.h>

#include <format>
#include <span>
#include <string>
#include <string_view>
#include <utility>

static void ValidateFeatureSupport(const cgltf_material& material)
{
	const std::pair<cgltf_bool, std::string_view> unsupportedFeatures[] = {
		{material.has_pbr_specular_glossiness, "KHR_materials_pbrSpecularGlossiness"},
		{material.unlit, "KHR_materials_unlit"},
		{material.has_clearcoat, "KHR_materials_clearcoat"},
		{material.has_iridescence, "KHR_materials_iridescence"},
		{material.has_anisotropy, "KHR_materials_anisotropy"},
		{material.has_sheen, "KHR_materials_sheen"},
		{material.has_dispersion, "KHR_materials_dispersion"}};

	for (const auto& [bAuthored, name] : unsupportedFeatures)
	{
		if (bAuthored)
		{
			const std::string message = std::format("unsupported feature {}", name);
			throw Diagnostics::Error(message);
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

static float ReflectanceFromIor(float ior) noexcept
{
	const float amplitude = (ior - 1.0f) / (ior + 1.0f);
	const auto reflectanceFromIor = amplitude * amplitude;
	return reflectanceFromIor;
}

// KHR_materials_specular scales the reflectance that follows from the index of refraction. The engine keeps that
// reflectance as one number per material.
static float ReadReflectanceScale(const cgltf_specular& specular)
{
	const std::span<const cgltf_float, 3> color(specular.specular_color_factor);
	const bool bNeutral = color[0] == color[1] && color[1] == color[2];
	const bool bFullStrength = specular.specular_factor == 1.0f && !specular.specular_texture.texture;
	const bool bUnsupportedSpecular = !bNeutral || !bFullStrength;
	if (bUnsupportedSpecular)
	{
		throw Diagnostics::Error("unsupported KHR_materials_specular strength or tint");
	}

	const bool bHasTexture = static_cast<bool>(specular.specular_color_texture.texture);
	if (bHasTexture)
	{
		throw Diagnostics::Error("unsupported KHR_materials_specular map");
	}

	return color[0];
}

static void ApplyMaterialProperties(const cgltf_material& material, MaterialProperties& properties)
{
	const float strength = material.has_emissive_strength ? material.emissive_strength.emissive_strength : 1.0f;
	properties.EmissiveColor = {material.emissive_factor[0] * strength, material.emissive_factor[1] * strength, material.emissive_factor[2] * strength};

	properties.AlphaMode = ReadAlphaMode(material.alpha_mode);
	properties.AlphaCutoff = material.alpha_cutoff;
	properties.bDoubleSided = material.double_sided != 0;

	// cgltf fills the glTF defaults when the material omits pbrMetallicRoughness.
	const auto& pbr = material.pbr_metallic_roughness;
	properties.BaseColor = DirectX::XMFLOAT4(pbr.base_color_factor);
	properties.Metallic = pbr.metallic_factor;
	properties.Roughness = pbr.roughness_factor;

	const bool bHasIor = static_cast<bool>(material.has_ior);
	if (bHasIor)
	{
		properties.F0 = ReflectanceFromIor(material.ior.ior);
	}

	// Rays measure the thickness themselves, so only whether there is one matters (KHR_materials_volume).
	const bool bBoundsVolume = material.has_volume && material.volume.thickness_factor > 0.0f;
	const bool bHasSpecular = static_cast<bool>(material.has_specular);
	if (bHasSpecular)
	{
		const float scale = ReadReflectanceScale(material.specular);

		// The reflectance of a solid body also states how far it bends light, which this scale must not change.
		const bool bUnsupportedScale = bBoundsVolume && scale != 1.0f;
		if (bUnsupportedScale)
		{
			throw Diagnostics::Error("unsupported KHR_materials_specular strength on a material with a volume");
		}

		properties.F0 *= scale;
		const bool bF0AboveLimit = properties.F0 > 1.0f;
		if (bF0AboveLimit)
		{
			throw Diagnostics::Error("specular reflectance exceeds the supported range");
		}
	}

	properties.bThinWalled = !bBoundsVolume;
	const bool bHasTransmission = static_cast<bool>(material.has_transmission);
	if (bHasTransmission)
	{
		properties.TransmissionFactor = material.transmission.transmission_factor;
	}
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
	const bool bHasCoordinateSet = coordinateSet != 0;
	if (bHasCoordinateSet)
	{
		throw Diagnostics::Error("texture coordinate sets other than 0 are unsupported");
	}

	TextureCoordinateMapping mapping;
	mapping.Strength = view.scale;

	const bool bHasTransform = static_cast<bool>(view.has_transform);
	if (bHasTransform)
	{
		mapping.Offset = {view.transform.offset[0], view.transform.offset[1]};
		mapping.Scale = {view.transform.scale[0], view.transform.scale[1]};
		mapping.Rotation = view.transform.rotation;
	}

	{
		const cgltf_sampler* sampler = view.texture->sampler;
		const bool bHasSampler = static_cast<bool>(sampler);
		if (bHasSampler)
		{
			mapping.AddressU = ReadAddressMode(sampler->wrap_s);
			mapping.AddressV = ReadAddressMode(sampler->wrap_t);
		}
	}

	return mapping;
}

static std::filesystem::path ResolveImage(const cgltf_texture_view& view, const std::filesystem::path& directory)
{
	const cgltf_image* image = view.texture->image;
	const bool bUnsupportedImage = !image || view.texture->has_basisu;
	const bool bIsUnsupportedImage = bUnsupportedImage || view.texture->has_webp;
	if (bIsUnsupportedImage)
	{
		throw Diagnostics::Error("unsupported image reference or texture encoding");
	}

	const bool bHasBufferView = static_cast<bool>(image->buffer_view);
	if (!bHasBufferView)
	{
		const bool bHasUri = static_cast<bool>(image->uri);
		if (!bHasUri)
		{
			throw Diagnostics::Error("missing image URI");
		}

		std::string path = image->uri;
		auto* const pathData = path.data();
		const auto decodedLength = cgltf_decode_uri(pathData);
		path.resize(decodedLength);
		auto resolvedImage = ResolveSourceTexturePath(directory, path);
		return resolvedImage;
	}

	const std::string_view mime = image->mime_type ? image->mime_type : "";
	const bool bUnsupportedMime = mime != "image/png" && mime != "image/jpeg";
	if (bUnsupportedMime)
	{
		throw Diagnostics::Error("Unsupported embedded glTF image encoding.");
	}

	const auto* data = cgltf_buffer_view_data(image->buffer_view);
	const auto size = image->buffer_view->size;
	const bool bMissingData = !data || !size;
	if (bMissingData)
	{
		throw Diagnostics::Error("Missing embedded glTF image data.");
	}

	const std::string_view bytes(reinterpret_cast<const char*>(data), size);
	auto resolvedImage = ExtractEmbeddedImage(bytes, mime == "image/png" ? "png" : "jpg");
	return resolvedImage;
}

static void ApplyMaterialTextures(const cgltf_material& source, const std::filesystem::path& directory, ImportedMaterial& material)
{
	const auto assign = [&](ImportedTextureSlot slot, const cgltf_texture_view& view)
	{
		const bool bHasTexture = static_cast<bool>(view.texture);
		if (bHasTexture)
		{
			const auto mapping = ReadTextureMapping(view);
			material.TextureSources.push_back({slot, ResolveImage(view, directory), mapping});
		}
	};

	const auto& pbr = source.pbr_metallic_roughness;
	assign(TextureGroup::Diffuse, pbr.base_color_texture);
	assign(TextureGroup::NormalMap, source.normal_texture);
	assign(TextureGroup::AmbientOcclusion, source.occlusion_texture);
	assign(TextureGroup::Emissive, source.emissive_texture);
	assign(PackedTexture::MetallicRoughness, pbr.metallic_roughness_texture);
	assign(TextureGroup::Transmission, source.transmission.transmission_texture);
}

void ImportGltfMaterials(const cgltf_data& data, const std::filesystem::path& sourceDirectory, ImportedScene& importedScene)
{
	for (const cgltf_material& source : std::span(data.materials, data.materials_count))
	{
		auto& material = importedScene.Materials.emplace_back();
		material.Name = source.name ? source.name : "";

		try
		{
			ValidateFeatureSupport(source);
			ApplyMaterialProperties(source, material.Properties);
			ApplyMaterialTextures(source, sourceDirectory, material);
		}
		catch (const Diagnostics::Error& error)
		{
			const char* reason = error.what();
			const std::string message = std::format("glTF material {}: {}.", importedScene.Materials.size() - 1, reason);
			throw Diagnostics::Error(message);
		}
	}
}
