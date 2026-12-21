#include "Assets/Public/Cooked/CookedAssetPaths.h"

#include "MaterialCooker.h"
#include "CookedMaterialAssetBuild.h"
#include "TextureCookRequestBuilder.h"
#include "Types/ImportedMaterial.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Hash/HashUtils.h"
#include "Core/Public/Paths/PathUtils.h"

#include <optional>

static std::string BuildCookedTextureReferencePath(const std::filesystem::path& outputPath)
{
	const std::optional<std::filesystem::path> relativePath = Paths::TryMakeRelativeUnderRoot(outputPath, Filesystem::GetCookedAssetRootPath());
	if (!relativePath)
	{
		throw Diagnostics::Error("Cooked texture output path is outside the cooked asset root: '" + outputPath.string() + "'.");
	}

	return relativePath->generic_string();
}

std::vector<CookedMaterialAssetBuild> MaterialCooker::BuildMaterialAssets(std::span<const ImportedMaterial> materials, std::string_view sceneAssetId)
{
	std::vector<CookedMaterialAssetBuild> assets;
	assets.reserve(materials.size());

	for (std::size_t materialIndex = 0; materialIndex < materials.size(); ++materialIndex)
	{
		const auto& importedMaterial = materials[materialIndex];
		auto& material = assets.emplace_back();
		material.assetId = Hash::Fnv1a64(std::string(sceneAssetId) + "#material#" + std::to_string(materialIndex));
		material.properties = importedMaterial.properties;
		material.textureReferences.reserve(importedMaterial.textureSources.size());
		for (const ImportedTextureSource& texture : importedMaterial.textureSources)
		{
			const auto request = BuildTextureCookRequest(texture);
			material.textureReferences.push_back({BuildCookedTextureReferencePath(request.outputPath), request.policy.textureGroup, texture.mapping});
		}
	}

	return assets;
}
