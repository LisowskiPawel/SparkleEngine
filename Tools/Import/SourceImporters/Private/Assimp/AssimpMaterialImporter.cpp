// Imports material properties and texture sources from an Assimp scene.

#include "Assimp/AssimpImporter.h"

#include "Core/Public/Diagnostics/Error.h"
#include "SourceTexturePathResolver.h"

#include <assimp/material.h>
#include <assimp/scene.h>

#include <algorithm>
#include <format>
#include <optional>
#include <span>
#include <string_view>

struct AssimpTextureSlot final
{
	TextureGroup Group;
	aiTextureType PreferredType;
	aiTextureType AlternateType = aiTextureType_NONE;
};

static constexpr AssimpTextureSlot kTextureSlots[] = {
	{TextureGroup::Diffuse, aiTextureType_BASE_COLOR, aiTextureType_DIFFUSE},
	{TextureGroup::NormalMap, aiTextureType_NORMALS},
	{TextureGroup::Roughness, aiTextureType_DIFFUSE_ROUGHNESS},
	{TextureGroup::Metallic, aiTextureType_METALNESS},
	{TextureGroup::AmbientOcclusion, aiTextureType_AMBIENT_OCCLUSION},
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
		const auto typeName = aiTextureTypeToString(type);
		const std::string errorMessage = std::format("unsupported {} texture count, mapping or blend", typeName);
		throw Diagnostics::Error(errorMessage);
	}

	const std::string_view authoredPath = path.C_Str();
	if (authoredPath.starts_with('*'))
	{
		const std::string message = std::format("embedded texture '{}'; reference an external texture file instead", authoredPath);
		throw Diagnostics::Error(message);
	}
	return ResolveSourceTexturePath(sourceDirectory, authoredPath);
}

// FBX scales a picture from its lower left corner, the engine from the upper left one. Assimp has turned the sign of the
// vertical offset already, but not the scale's share in it.
static TextureCoordinateMapping ReadTextureMapping(const aiMaterial& material, aiTextureType type)
{
	aiUVTransform transform;
	material.Get(AI_MATKEY_UVTRANSFORM(type, 0), transform);
	if (transform.mRotation != 0.0f)
	{
		const auto typeName = aiTextureTypeToString(type);
		const std::string message = std::format("unsupported {} texture rotation", typeName);
		throw Diagnostics::Error(message);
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
		const std::string message = std::format("unsupported shading model {}", shadingModel);
		throw Diagnostics::Error(message);
	}
}

static void ApplyMaterialProperties(const aiMaterial& material, ImportedMaterial& importedMaterial)
{
	auto& properties = importedMaterial.Properties;
	aiColor4D baseColor;
	const bool bHasBaseColor = material.Get(AI_MATKEY_BASE_COLOR, baseColor) == AI_SUCCESS;
	if (bHasBaseColor || material.Get(AI_MATKEY_COLOR_DIFFUSE, baseColor) == AI_SUCCESS)
	{
		properties.BaseColor = {baseColor.r, baseColor.g, baseColor.b, baseColor.a};
	}
	aiColor4D emissiveColor;
	if (material.Get(AI_MATKEY_COLOR_EMISSIVE, emissiveColor) == AI_SUCCESS)
	{
		properties.EmissiveColor = {emissiveColor.r, emissiveColor.g, emissiveColor.b};
	}
	float opacity = 1.0f;
	if (material.Get(AI_MATKEY_OPACITY, opacity) == AI_SUCCESS && opacity != 1.0f)
	{
		if (properties.BaseColor.w != 1.0f && properties.BaseColor.w != opacity)
		{
			throw Diagnostics::Error("conflicting base colour alpha and opacity");
		}
		properties.BaseColor.w = opacity;
	}
	if (properties.BaseColor.w < 1.0f)
	{
		properties.AlphaMode = AlphaMode::Blend;
	}
	int twoSided = 0;
	material.Get(AI_MATKEY_TWOSIDED, twoSided);
	properties.bDoubleSided = twoSided != 0;
	material.Get(AI_MATKEY_TRANSMISSION_FACTOR, properties.TransmissionFactor);

	// Texture-only inputs have unit gain. An explicit factor, including zero, takes precedence.
	const bool bPacked = importedMaterial.FindTexture(PackedTexture::OcclusionRoughnessMetallic) != nullptr;
	const bool bHasMetallic = material.Get(AI_MATKEY_METALLIC_FACTOR, properties.Metallic) == AI_SUCCESS;
	const bool bHasRoughness = material.Get(AI_MATKEY_ROUGHNESS_FACTOR, properties.Roughness) == AI_SUCCESS;
	if (!bHasMetallic)
	{
		const bool bHasMetallicTexture = bPacked || importedMaterial.FindTexture(TextureGroup::Metallic);
		if (bHasMetallicTexture)
		{
			properties.Metallic = 1.0f;
		}
	}
	if (!bHasRoughness)
	{
		const bool bHasRoughnessTexture = bPacked || importedMaterial.FindTexture(TextureGroup::Roughness);
		if (bHasRoughnessTexture)
		{
			properties.Roughness = 1.0f;
		}
	}
}

static void ValidateTextureTypes(const aiMaterial& material)
{
	for (int value = aiTextureType_DIFFUSE; value <= static_cast<int>(AI_TEXTURE_TYPE_MAX); ++value)
	{
		const auto type = static_cast<aiTextureType>(value);
		const bool bHandledSeparately = type == aiTextureType_OPACITY || type == aiTextureType_SPECULAR;
		if (material.GetTextureCount(type) == 0 || bHandledSeparately)
		{
			continue;
		}
		const bool bMappedSlot = std::ranges::any_of(kTextureSlots, [type](const AssimpTextureSlot& slot) { return type == slot.PreferredType || type == slot.AlternateType; });
		if (!bMappedSlot)
		{
			const auto typeName = aiTextureTypeToString(type);
			const std::string message = std::format("unsupported texture type {}", typeName);
			throw Diagnostics::Error(message);
		}
	}
}

static void ApplyTextures(const aiMaterial& material, const std::filesystem::path& sourceDirectory, bool bSpecularTextureIsOrm, ImportedMaterial& importedMaterial)
{
	ValidateTextureTypes(material);
	auto& textures = importedMaterial.TextureSources;
	const auto packed = ResolveTexturePath(material, sourceDirectory, aiTextureType_SPECULAR);
	if (packed)
	{
		if (!bSpecularTextureIsOrm)
		{
			const auto packedText = packed->string();
			const std::string message = std::format("unsupported specular texture '{}'", packedText);
			throw Diagnostics::Error(message);
		}
		const auto mapping = ReadTextureMapping(material, aiTextureType_SPECULAR);
		textures.push_back({PackedTexture::OcclusionRoughnessMetallic, *packed, mapping});
	}
	for (const AssimpTextureSlot& slot : kTextureSlots)
	{
		const auto preferred = ResolveTexturePath(material, sourceDirectory, slot.PreferredType);
		const auto alternate = ResolveTexturePath(material, sourceDirectory, slot.AlternateType);
		const bool bBothAuthored = preferred && alternate;
		if (bBothAuthored && *preferred != *alternate)
		{
			const auto preferredTypeName = aiTextureTypeToString(slot.PreferredType);
			const auto alternateTypeName = aiTextureTypeToString(slot.AlternateType);
			const std::string errorMessage = std::format("conflicting {} and {} textures", preferredTypeName, alternateTypeName);
			throw Diagnostics::Error(errorMessage);
		}
		if (!preferred && !alternate)
		{
			continue;
		}

		const bool bMaterialChannel = slot.Group == TextureGroup::Roughness || slot.Group == TextureGroup::Metallic;
		const bool bPackedChannel = slot.Group == TextureGroup::AmbientOcclusion || bMaterialChannel;
		if (packed && bPackedChannel)
		{
			throw Diagnostics::Error("conflicting packed and individual material textures");
		}
		const TextureCoordinateMapping mapping = ReadTextureMapping(material, preferred ? slot.PreferredType : slot.AlternateType);
		textures.push_back({slot.Group, preferred ? *preferred : *alternate, mapping});
	}
	if (const auto opacity = ResolveTexturePath(material, sourceDirectory, aiTextureType_OPACITY))
	{
		const auto* diffuse = importedMaterial.FindTexture(TextureGroup::Diffuse);
		if (!diffuse || diffuse->SourcePath != *opacity)
		{
			throw Diagnostics::Error("separate opacity textures are unsupported");
		}
		importedMaterial.Properties.AlphaMode = AlphaMode::Blend;
	}
}

void ImportAssimpMaterials(const aiScene& scene, const std::filesystem::path& sourceDirectory, bool bSpecularTextureIsOrm, ImportedScene& importedScene)
{
	for (const aiMaterial* material : std::span(scene.mMaterials, scene.mNumMaterials))
	{
		auto& importedMaterial = importedScene.Materials.emplace_back();
		importedMaterial.Name = material->GetName().C_Str();
		try
		{
			ValidateShadingModel(*material);
			ApplyTextures(*material, sourceDirectory, bSpecularTextureIsOrm, importedMaterial);
			ApplyMaterialProperties(*material, importedMaterial);
		}
		catch (const Diagnostics::Error& error)
		{
			const char* reason = error.what();
			const std::string message = std::format("Assimp material {}: {}", importedScene.Materials.size() - 1, reason);
			throw Diagnostics::Error(message);
		}
	}
}
