#include "Gltf/Materials/GltfMaterialTextureMapper.h"

#include "Core/Public/Diagnostics/Error.h"
#include "SourceTexturePathResolver.h"
#include "Types/ImportedMaterial.h"

#include <cgltf.h>

#include <format>
#include <initializer_list>
#include <string_view>

namespace GltfMaterialTextureMapper
{
	static std::filesystem::path ResolveTexturePath(const cgltf_texture& texture, ImportedMaterialIndex materialIndex, const std::filesystem::path& sourceDirectory, std::string_view slotName)
	{
		if (texture.has_basisu || texture.has_webp)
		{
			throw Diagnostics::Error(std::format("glTF material {} uses an unsupported {} texture encoding.", materialIndex, slotName));
		}

		if (texture.image && texture.image->uri)
		{
			const std::string_view texturePathString = texture.image->uri;
			if (texturePathString.empty())
			{
				throw Diagnostics::Error(std::format("glTF material {} has an empty {} texture URI.", materialIndex, slotName));
			}

			return SourceTexturePathResolver::ResolveExistingFile(sourceDirectory, texturePathString);
		}

		if (texture.image && texture.image->buffer_view)
		{
			throw Diagnostics::Error(std::format("glTF material {} uses an unsupported embedded {} texture.", materialIndex, slotName));
		}

		throw Diagnostics::Error(std::format("glTF material {} has no supported {} texture source.", materialIndex, slotName));
	}

	static TextureCoordinateMapping ReadTextureMapping(const cgltf_texture_view& textureView, ImportedMaterialIndex materialIndex, std::string_view slotName)
	{
		const auto texCoord = textureView.has_transform && textureView.transform.has_texcoord ? textureView.transform.texcoord : textureView.texcoord;
		if (texCoord != 0)
		{
			throw Diagnostics::Error(std::format("glTF material {} uses an unsupported {} texture coordinate mapping.", materialIndex, slotName));
		}

		TextureCoordinateMapping mapping;
		mapping.Strength = textureView.scale;
		if (textureView.has_transform)
		{
			mapping.Offset = {textureView.transform.offset[0], textureView.transform.offset[1]};
			mapping.Scale = {textureView.transform.scale[0], textureView.transform.scale[1]};
			mapping.Rotation = textureView.transform.rotation;
		}

		if (const cgltf_sampler* sampler = textureView.texture->sampler)
		{
			auto addressMode = [](cgltf_wrap_mode wrap)
			{
				switch (wrap)
				{
					case cgltf_wrap_mode_clamp_to_edge:
						return TextureAddressMode::ClampToEdge;
					case cgltf_wrap_mode_mirrored_repeat:
						return TextureAddressMode::MirroredRepeat;
					case cgltf_wrap_mode_repeat:
					default:
						return TextureAddressMode::Repeat;
				}
			};

			mapping.AddressU = addressMode(sampler->wrap_s);
			mapping.AddressV = addressMode(sampler->wrap_t);
		}
		return mapping;
	}

	struct TextureDestination final
	{
		TextureGroup Group;
		TextureChannelMask ChannelMask = TextureChannelMask::Rgba;
	};

	static void AssignTexture(
		const cgltf_texture_view& textureView,
		ImportedMaterialIndex materialIndex,
		const std::filesystem::path& sourceDirectory,
		std::string_view slotName,
		ImportedMaterial& importedMaterial,
		std::initializer_list<TextureDestination> destinations)
	{
		if (!textureView.texture)
		{
			return;
		}

		const TextureCoordinateMapping mapping = ReadTextureMapping(textureView, materialIndex, slotName);
		const std::filesystem::path texturePath = ResolveTexturePath(*textureView.texture, materialIndex, sourceDirectory, slotName);
		for (const auto& destination : destinations)
		{
			importedMaterial.textureSources.push_back({destination.Group, texturePath, destination.ChannelMask, mapping});
		}
	}

	void Apply(const cgltf_material& material, ImportedMaterialIndex materialIndex, const std::filesystem::path& sourceDirectory, ImportedMaterial& importedMaterial)
	{
		if (material.has_pbr_metallic_roughness)
		{
			AssignTexture(material.pbr_metallic_roughness.base_color_texture, materialIndex, sourceDirectory, "base-color", importedMaterial, {{TextureGroup::Diffuse}});
		}
		AssignTexture(material.normal_texture, materialIndex, sourceDirectory, "normal", importedMaterial, {{TextureGroup::NormalMap}});
		AssignTexture(material.occlusion_texture, materialIndex, sourceDirectory, "occlusion", importedMaterial, {{TextureGroup::AmbientOcclusion, TextureChannelMask::Red}});
		AssignTexture(material.emissive_texture, materialIndex, sourceDirectory, "emissive", importedMaterial, {{TextureGroup::Emissive}});
		if (material.has_pbr_metallic_roughness)
		{
			AssignTexture(
				material.pbr_metallic_roughness.metallic_roughness_texture,
				materialIndex,
				sourceDirectory,
				"metallic-roughness",
				importedMaterial,
				{{TextureGroup::Roughness, TextureChannelMask::Green}, {TextureGroup::Metallic, TextureChannelMask::Blue}});
		}
	}
}
