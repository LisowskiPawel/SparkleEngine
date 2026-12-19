#include "Assimp/AssimpMaterialImporter.h"

#include "Core/Public/Diagnostics/Error.h"
#include "SourceTexturePathResolver.h"
#include "Types/ImportedScene.h"

#include <assimp/material.h>
#include <assimp/scene.h>

#include <algorithm>
#include <array>
#include <format>
#include <optional>
#include <string>
#include <string_view>
#include <utility>

struct AssimpMaterialTextureMapping final
{
	TextureGroup Group = TextureGroup::Default;
	aiTextureType PreferredType = aiTextureType_NONE;
	std::string_view PreferredName;
	aiTextureType AlternateType = aiTextureType_NONE;
	std::string_view AlternateName;
	TextureChannelMask ChannelMask = TextureChannelMask::Rgba;
};

static constexpr std::array<AssimpMaterialTextureMapping, 6> g_assimpMaterialTextureMappings = {
    AssimpMaterialTextureMapping{
        .Group = TextureGroup::Diffuse,
        .PreferredType = aiTextureType_BASE_COLOR,
        .PreferredName = "base-color",
        .AlternateType = aiTextureType_DIFFUSE,
        .AlternateName = "diffuse"},
    AssimpMaterialTextureMapping{.Group = TextureGroup::NormalMap, .PreferredType = aiTextureType_NORMALS, .PreferredName = "normal", .AlternateType = aiTextureType_HEIGHT, .AlternateName = "height"},
    AssimpMaterialTextureMapping{.Group = TextureGroup::Roughness, .PreferredType = aiTextureType_DIFFUSE_ROUGHNESS, .PreferredName = "roughness", .ChannelMask = TextureChannelMask::Red},
    AssimpMaterialTextureMapping{.Group = TextureGroup::Metallic, .PreferredType = aiTextureType_METALNESS, .PreferredName = "metallic", .ChannelMask = TextureChannelMask::Red},
    AssimpMaterialTextureMapping{
        .Group = TextureGroup::AmbientOcclusion,
        .PreferredType = aiTextureType_AMBIENT_OCCLUSION,
        .PreferredName = "occlusion",
        .AlternateType = aiTextureType_LIGHTMAP,
        .AlternateName = "light-map",
        .ChannelMask = TextureChannelMask::Red},
    AssimpMaterialTextureMapping{
        .Group = TextureGroup::Emissive,
        .PreferredType = aiTextureType_EMISSION_COLOR,
        .PreferredName = "emission-color",
        .AlternateType = aiTextureType_EMISSIVE,
        .AlternateName = "emissive"}};

static std::optional<std::string> ReadTextureReference(const aiMaterial& material, ImportedMaterialIndex materialIndex, aiTextureType textureType, std::string_view slotName)
{
	const unsigned int textureCount = material.GetTextureCount(textureType);
	if (textureCount == 0)
	{
		return std::nullopt;
	}
	if (textureCount > 1)
	{
		throw Diagnostics::Error(std::format("Assimp material {} has multiple {} textures.", materialIndex, slotName));
	}

	aiString texturePath;
	aiTextureMapping mapping = aiTextureMapping_UV;
	unsigned int uvIndex = 0;
	ai_real blend = 1.0f;
	aiTextureOp operation = aiTextureOp_Multiply;
	if (material.GetTexture(textureType, 0, &texturePath, &mapping, &uvIndex, &blend, &operation) != AI_SUCCESS)
	{
		throw Diagnostics::Error(std::format("Cannot read the {} texture reference for Assimp material {}.", slotName, materialIndex));
	}
	const bool bPrimaryUvMapping = mapping == aiTextureMapping_UV && uvIndex == 0;
	const bool bMultiplicativeBlend = blend == 1.0f && operation == aiTextureOp_Multiply;
	if (!bPrimaryUvMapping || !bMultiplicativeBlend)
	{
		throw Diagnostics::Error(std::format("Assimp material {} uses an unsupported {} texture mapping.", materialIndex, slotName));
	}

	std::string authoredPath = texturePath.C_Str();
	if (authoredPath.empty())
	{
		throw Diagnostics::Error(std::format("Assimp material {} has an empty {} texture path.", materialIndex, slotName));
	}

	return authoredPath;
}

static void ValidateShadingModel(const aiMaterial& material, ImportedMaterialIndex materialIndex)
{
	int shadingModel = 0;
	if (material.Get(AI_MATKEY_SHADING_MODEL, shadingModel) != AI_SUCCESS)
	{
		return;
	}

	switch (static_cast<aiShadingMode>(shadingModel))
	{
		case aiShadingMode_NoShading:
		case aiShadingMode_Flat:
		case aiShadingMode_Gouraud:
		case aiShadingMode_Phong:
		case aiShadingMode_Blinn:
		case aiShadingMode_PBR_BRDF:
			return;
		default:
			throw Diagnostics::Error(std::format("Assimp material {} uses unsupported shading model {}.", materialIndex, shadingModel));
	}
}

static void ApplyMaterialColors(const aiMaterial& material, ImportedMaterial& importedMaterial)
{
	aiColor4D baseColor;
	const bool bBaseColorRead = aiGetMaterialColor(&material, AI_MATKEY_BASE_COLOR, &baseColor) == AI_SUCCESS;
	const bool bDiffuseColorRead = !bBaseColorRead && aiGetMaterialColor(&material, AI_MATKEY_COLOR_DIFFUSE, &baseColor) == AI_SUCCESS;

	if (bBaseColorRead || bDiffuseColorRead)
	{
		importedMaterial.baseColor = DirectX::XMFLOAT4(baseColor.r, baseColor.g, baseColor.b, baseColor.a);
	}

	aiColor4D emissiveColor;
	if (aiGetMaterialColor(&material, AI_MATKEY_COLOR_EMISSIVE, &emissiveColor) == AI_SUCCESS)
	{
		importedMaterial.emissiveColor = DirectX::XMFLOAT3(emissiveColor.r, emissiveColor.g, emissiveColor.b);
	}
}

static void ApplyMaterialFactors(const aiMaterial& material, ImportedMaterial& importedMaterial)
{
	ai_real opacity = 1.0f;
	if (material.Get(AI_MATKEY_OPACITY, opacity) == AI_SUCCESS)
	{
		importedMaterial.baseColor.w = static_cast<float>(opacity);
		if (importedMaterial.baseColor.w < 1.0f)
		{
			importedMaterial.alphaMode = AlphaMode::Blend;
		}
	}

	ai_real metallic = 0.0f;
	if (material.Get(AI_MATKEY_METALLIC_FACTOR, metallic) == AI_SUCCESS)
	{
		importedMaterial.metallic = static_cast<float>(metallic);
	}

	ai_real roughness = 0.5f;
	if (material.Get(AI_MATKEY_ROUGHNESS_FACTOR, roughness) == AI_SUCCESS)
	{
		importedMaterial.roughness = static_cast<float>(roughness);
	}

	int twoSided = 0;
	if (material.Get(AI_MATKEY_TWOSIDED, twoSided) == AI_SUCCESS)
	{
		importedMaterial.bDoubleSided = twoSided != 0;
	}
}

static std::optional<std::filesystem::path> ResolveExternalTexturePath(
    const aiMaterial& material,
    ImportedMaterialIndex materialIndex,
    const std::filesystem::path& sourceDirectory,
    aiTextureType textureType,
    std::string_view slotName)
{
	const std::optional<std::string> texturePath = ReadTextureReference(material, materialIndex, textureType, slotName);
	if (!texturePath)
	{
		return std::nullopt;
	}

	if (texturePath->front() == '*')
	{
		throw Diagnostics::Error(std::format("Assimp material {} uses embedded {} texture '{}'. Reference an external texture file instead.", materialIndex, slotName, *texturePath));
	}

	return SourceTexturePathResolver::ResolveExistingFile(sourceDirectory, *texturePath);
}

static std::optional<std::filesystem::path> ResolvePreferredTexturePath(
    const aiMaterial& material,
    ImportedMaterialIndex materialIndex,
    const std::filesystem::path& sourceDirectory,
    const AssimpMaterialTextureMapping& mapping)
{
	const auto preferredPath = ResolveExternalTexturePath(material, materialIndex, sourceDirectory, mapping.PreferredType, mapping.PreferredName);
	const auto alternatePath = mapping.AlternateType != aiTextureType_NONE ? ResolveExternalTexturePath(material, materialIndex, sourceDirectory, mapping.AlternateType, mapping.AlternateName)
	                                                                       : std::nullopt;
	const bool bBothTexturesPresent = preferredPath && alternatePath;
	const bool bConflictingTextures = bBothTexturesPresent && *preferredPath != *alternatePath;
	if (bConflictingTextures)
	{
		throw Diagnostics::Error(std::format("Assimp material {} assigns conflicting {} and {} textures.", materialIndex, mapping.PreferredName, mapping.AlternateName));
	}

	return preferredPath ? preferredPath : alternatePath;
}

static void ValidateTextureMappings(const aiMaterial& material, ImportedMaterialIndex materialIndex)
{
	for (int textureTypeValue = static_cast<int>(aiTextureType_DIFFUSE); textureTypeValue <= static_cast<int>(AI_TEXTURE_TYPE_MAX); ++textureTypeValue)
	{
		const aiTextureType textureType = static_cast<aiTextureType>(textureTypeValue);
		// Sparkle keeps scalar F0, scalar opacity and diffuse alpha for legacy FBX materials.
		const bool bLegacySlot = textureType == aiTextureType_SPECULAR || textureType == aiTextureType_OPACITY;
		const bool bMappedSlot = std::ranges::any_of(
		    g_assimpMaterialTextureMappings,
		    [textureType](const AssimpMaterialTextureMapping& mapping) { return textureType == mapping.PreferredType || textureType == mapping.AlternateType; });

		const bool bSupported = bLegacySlot || bMappedSlot;
		if (!bSupported && material.GetTextureCount(textureType) > 0)
		{
			throw Diagnostics::Error(std::format("Assimp material {} uses unsupported texture resource type {}.", materialIndex, aiTextureTypeToString(textureType)));
		}
	}
}

static void ApplyTextureMappings(const aiMaterial& material, ImportedMaterialIndex materialIndex, const std::filesystem::path& sourceDirectory, ImportedMaterial& importedMaterial)
{
	ValidateTextureMappings(material, materialIndex);

	for (const AssimpMaterialTextureMapping& mapping : g_assimpMaterialTextureMappings)
	{
		std::optional<std::filesystem::path> texturePath = ResolvePreferredTexturePath(material, materialIndex, sourceDirectory, mapping);

		if (!texturePath)
		{
			continue;
		}

		importedMaterial.textureSources.push_back({mapping.Group, std::move(*texturePath), mapping.ChannelMask});
		if (mapping.Group == TextureGroup::Roughness)
		{
			importedMaterial.roughness = 1.0f;
		}
		if (mapping.Group == TextureGroup::Metallic)
		{
			importedMaterial.metallic = 1.0f;
		}
	}
}

static ImportedMaterial ExtractMaterial(const aiMaterial& material, ImportedMaterialIndex materialIndex, const std::filesystem::path& sourceDirectory)
{
	ImportedMaterial importedMaterial;
	ValidateShadingModel(material, materialIndex);
	ApplyMaterialColors(material, importedMaterial);
	ApplyMaterialFactors(material, importedMaterial);
	ApplyTextureMappings(material, materialIndex, sourceDirectory, importedMaterial);
	return importedMaterial;
}

void AssimpMaterialImporter::ImportMaterials(const aiScene& scene, const std::filesystem::path& sourceDirectory, ImportedScene& importedScene)
{
	for (unsigned int materialIndex = 0; materialIndex < scene.mNumMaterials; ++materialIndex)
	{
		if (scene.mMaterials[materialIndex] == nullptr)
		{
			throw Diagnostics::Error(std::format("Assimp material {} is null.", materialIndex));
		}

		ImportedMaterial importedMaterial = ExtractMaterial(*scene.mMaterials[materialIndex], materialIndex, sourceDirectory);
		importedScene.materials.push_back(std::move(importedMaterial));
	}
}
