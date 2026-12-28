// Imports material properties and texture sources from an Assimp scene.

#include "Assimp/AssimpImporter.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Diagnostics/Logger.h"
#include "SourceTexturePathResolver.h"

#include <assimp/material.h>
#include <assimp/scene.h>

#include <algorithm>
#include <format>
#include <optional>
#include <span>
#include <string_view>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(LogAssimpMaterials, "Import.Assimp.Materials");

struct AssimpTextureSlot final
{
	TextureGroup Group;
	aiTextureType PreferredType;
	aiTextureType AlternateType = aiTextureType_NONE;
	TextureChannelMask ChannelMask = TextureChannelMask::Rgba;
};

// The ORCA exports document _Specular as packed occlusion, roughness and metalness.
static constexpr AssimpTextureSlot kTextureSlots[] = {
	{TextureGroup::Diffuse, aiTextureType_BASE_COLOR, aiTextureType_DIFFUSE},
	{TextureGroup::NormalMap, aiTextureType_NORMALS},
	{TextureGroup::Roughness, aiTextureType_DIFFUSE_ROUGHNESS, aiTextureType_NONE, TextureChannelMask::Red},
	{TextureGroup::Metallic, aiTextureType_METALNESS, aiTextureType_NONE, TextureChannelMask::Red},
	{TextureGroup::AmbientOcclusion, aiTextureType_AMBIENT_OCCLUSION, aiTextureType_NONE, TextureChannelMask::Red},
	{TextureGroup::AmbientOcclusion, aiTextureType_SPECULAR, aiTextureType_NONE, TextureChannelMask::Red},
	{TextureGroup::Roughness, aiTextureType_SPECULAR, aiTextureType_NONE, TextureChannelMask::Green},
	{TextureGroup::Metallic, aiTextureType_SPECULAR, aiTextureType_NONE, TextureChannelMask::Blue},
	{TextureGroup::Emissive, aiTextureType_EMISSION_COLOR, aiTextureType_EMISSIVE}};

static std::optional<std::filesystem::path> ResolveTexturePath(const aiMaterial& material, const std::filesystem::path& sourceDirectory, aiTextureType type)
{
	const unsigned int textureCount = type == aiTextureType_NONE ? 0 : material.GetTextureCount(type);
	if (textureCount == 0)
	{
		return std::nullopt;
	}

	aiString path;
	aiTextureMapping mapping = aiTextureMapping_UV;
	unsigned int uvIndex = 0;
	ai_real blend = 1.0f;
	aiTextureOp operation = aiTextureOp_Multiply;
	const bool bRead = material.GetTexture(type, 0, &path, &mapping, &uvIndex, &blend, &operation) == AI_SUCCESS;
	const bool bSingleTexture = bRead && textureCount == 1;
	const bool bPrimaryUvMapping = mapping == aiTextureMapping_UV && uvIndex == 0;
	const bool bMultiplicativeBlend = blend == 1.0f && operation == aiTextureOp_Multiply;
	const bool bSupportedMapping = bPrimaryUvMapping && bMultiplicativeBlend;
	if (!bSingleTexture || !bSupportedMapping)
	{
		throw Diagnostics::Error(std::format("unsupported {} texture count, mapping or blend", aiTextureTypeToString(type)));
	}

	const std::string_view authoredPath = path.C_Str();
	if (authoredPath.starts_with('*'))
	{
		throw Diagnostics::Error(std::format("embedded texture '{}'; reference an external texture file instead", authoredPath));
	}
	const auto resolved = ResolveSourceTexturePath(sourceDirectory, authoredPath);
	if (type == aiTextureType_SPECULAR && !resolved.stem().native().ends_with(L"_Specular"))
	{
		throw Diagnostics::Error(std::format("unsupported specular texture '{}'", authoredPath));
	}
	return resolved;
}

// FBX scales a picture from its lower left corner, the engine from the upper left one. Assimp has turned the sign of the
// vertical offset already, but not the scale's share in it.
static TextureCoordinateMapping ReadTextureMapping(const aiMaterial& material, aiTextureType type)
{
	aiUVTransform transform;
	material.Get(AI_MATKEY_UVTRANSFORM(type, 0), transform);
	if (transform.mRotation != 0.0f)
	{
		throw Diagnostics::Error(std::format("unsupported {} texture rotation", aiTextureTypeToString(type)));
	}

	TextureCoordinateMapping mapping;
	mapping.Offset = {transform.mTranslation.x, 1.0f - transform.mScaling.y + transform.mTranslation.y};
	mapping.Scale = {transform.mScaling.x, transform.mScaling.y};
	return mapping;
}

static void ValidateShadingModel(const aiMaterial& material)
{
	int shadingModel = aiShadingMode_Flat;
	material.Get(AI_MATKEY_SHADING_MODEL, shadingModel);
	constexpr int supported[] = {aiShadingMode_NoShading, aiShadingMode_Flat, aiShadingMode_Gouraud, aiShadingMode_Phong, aiShadingMode_Blinn, aiShadingMode_PBR_BRDF};
	if (std::ranges::find(supported, shadingModel) == std::ranges::end(supported))
	{
		throw Diagnostics::Error(std::format("unsupported shading model {}", shadingModel));
	}
}

static void ApplyMaterialProperties(const aiMaterial& material, MaterialProperties& properties)
{
	aiColor4D baseColor;
	if (material.Get(AI_MATKEY_BASE_COLOR, baseColor) == AI_SUCCESS || material.Get(AI_MATKEY_COLOR_DIFFUSE, baseColor) == AI_SUCCESS)
	{
		properties.baseColor = {baseColor.r, baseColor.g, baseColor.b, baseColor.a};
	}
	aiColor4D emissiveColor;
	if (material.Get(AI_MATKEY_COLOR_EMISSIVE, emissiveColor) == AI_SUCCESS)
	{
		properties.emissiveColor = {emissiveColor.r, emissiveColor.g, emissiveColor.b};
	}
	float opacity = 1.0f;
	if (material.Get(AI_MATKEY_OPACITY, opacity) == AI_SUCCESS && opacity != 1.0f)
	{
		if (properties.baseColor.w != 1.0f && properties.baseColor.w != opacity)
		{
			throw Diagnostics::Error("conflicting base colour alpha and opacity");
		}
		properties.baseColor.w = opacity;
	}
	if (properties.baseColor.w < 1.0f)
	{
		properties.alphaMode = AlphaMode::Blend;
	}
	int twoSided = 0;
	material.Get(AI_MATKEY_TWOSIDED, twoSided);
	properties.bDoubleSided = twoSided != 0;
	material.Get(AI_MATKEY_TRANSMISSION_FACTOR, properties.transmission);

	// Texture-only inputs have unit gain. An explicit factor, including zero, takes precedence.
	const bool bPacked = material.GetTextureCount(aiTextureType_SPECULAR) != 0;
	const bool bHasMetallic = material.Get(AI_MATKEY_METALLIC_FACTOR, properties.metallic) == AI_SUCCESS;
	const bool bHasRoughness = material.Get(AI_MATKEY_ROUGHNESS_FACTOR, properties.roughness) == AI_SUCCESS;
	if (!bHasMetallic && (bPacked || material.GetTextureCount(aiTextureType_METALNESS) != 0))
	{
		properties.metallic = 1.0f;
	}
	if (!bHasRoughness && (bPacked || material.GetTextureCount(aiTextureType_DIFFUSE_ROUGHNESS) != 0))
	{
		properties.roughness = 1.0f;
	}
}

static void ValidateTextureTypes(const aiMaterial& material)
{
	for (int value = aiTextureType_DIFFUSE; value <= static_cast<int>(AI_TEXTURE_TYPE_MAX); ++value)
	{
		const auto type = static_cast<aiTextureType>(value);
		if (material.GetTextureCount(type) == 0 || type == aiTextureType_OPACITY)
		{
			continue;
		}
		if (type == aiTextureType_HEIGHT)
		{
			SPDLOG_LOGGER_WARN(LogAssimpMaterials, "Material '{}': height maps are unsupported and were omitted.", material.GetName().C_Str());
			continue;
		}
		const bool bMappedSlot = std::ranges::any_of(kTextureSlots, [type](const AssimpTextureSlot& slot) { return type == slot.PreferredType || type == slot.AlternateType; });
		if (!bMappedSlot)
		{
			throw Diagnostics::Error(std::format("unsupported texture type {}", aiTextureTypeToString(type)));
		}
	}
}

static void ApplyTextures(const aiMaterial& material, const std::filesystem::path& sourceDirectory, ImportedMaterial& importedMaterial)
{
	ValidateTextureTypes(material);
	auto& textures = importedMaterial.textureSources;
	for (const AssimpTextureSlot& slot : kTextureSlots)
	{
		const auto preferred = ResolveTexturePath(material, sourceDirectory, slot.PreferredType);
		const auto alternate = ResolveTexturePath(material, sourceDirectory, slot.AlternateType);
		const bool bBothAuthored = preferred && alternate;
		if (bBothAuthored && *preferred != *alternate)
		{
			throw Diagnostics::Error(std::format("conflicting {} and {} textures", aiTextureTypeToString(slot.PreferredType), aiTextureTypeToString(slot.AlternateType)));
		}
		if (!preferred && !alternate)
		{
			continue;
		}

		if (std::ranges::find(textures, slot.Group, &ImportedTextureSource::textureGroup) != textures.end())
		{
			throw Diagnostics::Error("conflicting packed and individual material textures");
		}
		const TextureCoordinateMapping mapping = ReadTextureMapping(material, preferred ? slot.PreferredType : slot.AlternateType);
		textures.push_back({slot.Group, preferred ? *preferred : *alternate, slot.ChannelMask, mapping});
	}
	if (const auto opacity = ResolveTexturePath(material, sourceDirectory, aiTextureType_OPACITY))
	{
		const auto diffuse = std::ranges::find(textures, TextureGroup::Diffuse, &ImportedTextureSource::textureGroup);
		if (diffuse == textures.end() || diffuse->sourcePath != *opacity)
		{
			throw Diagnostics::Error("separate opacity textures are unsupported");
		}
		importedMaterial.properties.alphaMode = AlphaMode::Blend;
	}
}

void ImportAssimpMaterials(const aiScene& scene, const std::filesystem::path& sourceDirectory, ImportedScene& importedScene)
{
	for (const aiMaterial* material : std::span(scene.mMaterials, scene.mNumMaterials))
	{
		auto& importedMaterial = importedScene.materials.emplace_back();
		importedMaterial.name = material->GetName().C_Str();
		try
		{
			ValidateShadingModel(*material);
			ApplyMaterialProperties(*material, importedMaterial.properties);
			ApplyTextures(*material, sourceDirectory, importedMaterial);
		}
		catch (const Diagnostics::Error& error)
		{
			throw Diagnostics::Error(std::format("Assimp material {}: {}", importedScene.materials.size() - 1, error.what()));
		}
	}
}
