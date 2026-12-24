#include "Assets/Public/Cooked/CookedAssetPaths.h"

#include "MaterialCooker/Public/MaterialCooker.h"
#include "MaterialCooker/Public/CookedMaterialAssetBuild.h"
#include "TextureCookRequestBuilder.h"
#include "SourceImporters/Public/Types/ImportedMaterial.h"
#include "Core/Public/Hash/FnvHash.h"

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
			material.textureReferences.push_back({request.outputPath.lexically_relative(Filesystem::GetCookedAssetRootPath()).generic_string(), request.policy.textureGroup, texture.mapping});
		}
	}

	return assets;
}
