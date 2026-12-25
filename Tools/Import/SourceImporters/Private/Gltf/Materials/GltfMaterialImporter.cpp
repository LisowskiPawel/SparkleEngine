#include "Gltf/Materials/GltfMaterialImporter.h"

#include "Core/Public/Diagnostics/Error.h"
#include "SourceTexturePathResolver.h"
#include "SourceImporters/Public/Types/ImportedScene.h"

#include <cgltf.h>

#include <format>
#include <initializer_list>
#include <span>
#include <string_view>
#include <utility>

namespace GltfMaterialImporter
{
	static void ValidateFeatureSupport(const cgltf_material& material)
	{
		const std::pair<cgltf_bool, std::string_view> unsupportedFeatures[] = {
			{material.has_pbr_specular_glossiness, "KHR_materials_pbrSpecularGlossiness"},
			{material.unlit, "KHR_materials_unlit"},
			{material.has_specular, "KHR_materials_specular"},
			{material.has_iridescence, "KHR_materials_iridescence"},
			{material.has_dispersion, "KHR_materials_dispersion"}
		};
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

	static void ApplyMaterialProperties(const cgltf_material& material, Assets::MaterialProperties& properties)
	{
		const float strength = material.has_emissive_strength ? material.emissive_strength.emissive_strength : 1.0f;
		properties.emissiveColor = {material.emissive_factor[0] * strength, material.emissive_factor[1] * strength, material.emissive_factor[2] * strength};
		properties.alphaMode = ReadAlphaMode(material.alpha_mode);
		properties.alphaCutoff = material.alpha_cutoff;
		properties.doubleSided = material.double_sided ? 1u : 0u;
		// cgltf fills the glTF defaults when the material omits pbrMetallicRoughness.
		const auto& pbr = material.pbr_metallic_roughness;
		properties.baseColor = DirectX::XMFLOAT4(pbr.base_color_factor);
		properties.metallic = pbr.metallic_factor;
		properties.roughness = pbr.roughness_factor;
		if (material.has_ior)
		{
			const float f0 = (material.ior.ior - 1.0f) / (material.ior.ior + 1.0f);
			properties.f0 = f0 * f0;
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
		const bool bSupportedEncoding = !view.texture->has_basisu && !view.texture->has_webp;
		const bool bExternalImage = view.texture->image && view.texture->image->uri;
		if (!bSupportedEncoding || !bExternalImage)
		{
			throw Diagnostics::Error("textures must reference external image files; embedded, Basis and WebP images are unsupported");
		}

		const auto mapping = ReadTextureMapping(view);
		const auto path = ResolveSourceTexturePath(sourceDirectory, view.texture->image->uri);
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
	}

	void ImportMaterials(const cgltf_data& data, const std::filesystem::path& sourceDirectory, ImportedScene& importedScene)
	{
		for (const cgltf_material& source : std::span(data.materials, data.materials_count))
		{
			auto& material = importedScene.materials.emplace_back();
			try
			{
				ValidateFeatureSupport(source);
				ApplyMaterialProperties(source, material.properties);
				ApplyMaterialTextures(source, sourceDirectory, material);
			}
			catch (const Diagnostics::Error& error)
			{
				throw Diagnostics::Error(std::format("glTF material {}: {}.", importedScene.materials.size() - 1, error.what()));
			}
		}
	}
}
