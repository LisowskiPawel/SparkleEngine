// Imports material properties and texture sources from an FBX scene.

#include "Fbx/FbxImporter.h"

#include "Core/Public/Diagnostics/Error.h"
#include "SourceTexturePathResolver.h"

#include <assimp/material.h>
#include <assimp/scene.h>

#include <algorithm>
#include <format>
#include <optional>
#include <span>
#include <string_view>

struct FbxTextureSlot final
{
	TextureGroup Group;
	aiTextureType PreferredType;
	aiTextureType AlternateType = aiTextureType_NONE;
	TextureChannelMask ChannelMask = TextureChannelMask::Rgba;
};

// FBX has no slot for the metal-rough model. Bistro keeps roughness in the green and metalness in the blue channel of its
// specular maps (its README, and how NVIDIA's Falcor reads them).
static constexpr FbxTextureSlot kTextureSlots[] = {
	{TextureGroup::Diffuse, aiTextureType_BASE_COLOR, aiTextureType_DIFFUSE},
	{TextureGroup::NormalMap, aiTextureType_NORMALS, aiTextureType_HEIGHT},
	{TextureGroup::Roughness, aiTextureType_DIFFUSE_ROUGHNESS, aiTextureType_NONE, TextureChannelMask::Red},
	{TextureGroup::Roughness, aiTextureType_SPECULAR, aiTextureType_NONE, TextureChannelMask::Green},
	{TextureGroup::Metallic, aiTextureType_METALNESS, aiTextureType_NONE, TextureChannelMask::Red},
	{TextureGroup::Metallic, aiTextureType_SPECULAR, aiTextureType_NONE, TextureChannelMask::Blue},
	{TextureGroup::AmbientOcclusion, aiTextureType_AMBIENT_OCCLUSION, aiTextureType_LIGHTMAP, TextureChannelMask::Red},
	{TextureGroup::Emissive, aiTextureType_EMISSION_COLOR, aiTextureType_EMISSIVE}};

// FBX gives emission no unit. One stands for this many candela per square metre, the scale NVIDIA's Falcor applies to the
// emission of the Bistro interior.
static constexpr float kEmissionLuminance = 1000.0f;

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
		properties.emissiveColor = {emissiveColor.r * kEmissionLuminance, emissiveColor.g * kEmissionLuminance, emissiveColor.b * kEmissionLuminance};
	}
	// FBX does not tell glass from partial coverage. Falcor reads what is missing to full opacity as glass
	// (AssimpImporter.cpp), and Bistro's glasses and drinks are the materials that use it.
	float opacity = 1.0f;
	material.Get(AI_MATKEY_OPACITY, opacity);
	properties.transmission = 1.0f - opacity;

	// Assimp leaves the engine default in place when the source omits a factor.
	material.Get(AI_MATKEY_METALLIC_FACTOR, properties.metallic);
	material.Get(AI_MATKEY_ROUGHNESS_FACTOR, properties.roughness);
	// FBX cannot mark a material as double sided. Bistro and Falcor do it with this suffix of the material's name.
	const aiString name = material.GetName();
	properties.bDoubleSided = std::string_view(name.C_Str()).ends_with(".DoubleSided");
}

static void ValidateTextureTypes(const aiMaterial& material)
{
	for (int value = aiTextureType_DIFFUSE; value <= static_cast<int>(AI_TEXTURE_TYPE_MAX); ++value)
	{
		const auto type = static_cast<aiTextureType>(value);
		// Bistro links its base colour map here again, whose alpha the cooker reads anyway.
		const bool bOpacitySlot = type == aiTextureType_OPACITY;
		const bool bMappedSlot = std::ranges::any_of(kTextureSlots, [type](const FbxTextureSlot& slot) { return type == slot.PreferredType || type == slot.AlternateType; });
		const bool bSupported = bOpacitySlot || bMappedSlot;
		if (!bSupported && material.GetTextureCount(type) > 0)
		{
			throw Diagnostics::Error(std::format("unsupported texture type {}", aiTextureTypeToString(type)));
		}
	}
}

static void ApplyTextures(const aiMaterial& material, const std::filesystem::path& sourceDirectory, ImportedMaterial& importedMaterial)
{
	ValidateTextureTypes(material);
	for (const FbxTextureSlot& slot : kTextureSlots)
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

		const TextureCoordinateMapping mapping = ReadTextureMapping(material, preferred ? slot.PreferredType : slot.AlternateType);
		importedMaterial.textureSources.push_back({slot.Group, preferred ? *preferred : *alternate, slot.ChannelMask, mapping});
		if (slot.Group == TextureGroup::Roughness)
		{
			importedMaterial.properties.roughness = 1.0f;
		}
		if (slot.Group == TextureGroup::Metallic)
		{
			importedMaterial.properties.metallic = 1.0f;
		}
	}
}

void ImportFbxMaterials(const aiScene& scene, const std::filesystem::path& sourceDirectory, ImportedScene& importedScene)
{
	for (const aiMaterial* material : std::span(scene.mMaterials, scene.mNumMaterials))
	{
		auto& importedMaterial = importedScene.materials.emplace_back();
		importedMaterial.name = material->GetName().C_Str();
		importedMaterial.bOpacityInBaseColor = true;
		try
		{
			ValidateShadingModel(*material);
			ApplyMaterialProperties(*material, importedMaterial.properties);
			ApplyTextures(*material, sourceDirectory, importedMaterial);
		}
		catch (const Diagnostics::Error& error)
		{
			throw Diagnostics::Error(std::format("FBX material {}: {}", importedScene.materials.size() - 1, error.what()));
		}
		for (const ImportedTextureSource& texture : importedMaterial.textureSources)
		{
			if (texture.textureGroup == TextureGroup::Diffuse)
			{
				importedScene.sourceFiles.push_back(texture.sourcePath);
			}
		}
	}
}
