#include "PCH.h"
#include "Core/Public/Paths/CookedAssetPaths.h"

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

static Assets::CookedAssetId BuildMaterialAssetId(std::string_view sceneAssetId, std::size_t materialIndex)
{
	return Hash::Fnv1a64(std::string(sceneAssetId) + "#material#" + std::to_string(materialIndex));
}

static CookedMaterialAssetBuild BuildMaterialAsset(const ImportedMaterial& importedMaterial, std::string_view sceneAssetId, std::size_t materialIndex)
{
	CookedMaterialAssetBuild materialAsset;
	materialAsset.assetId = BuildMaterialAssetId(sceneAssetId, materialIndex);
	materialAsset.header.alphaMode = importedMaterial.alphaMode;
	materialAsset.header.baseColor = importedMaterial.baseColor;
	materialAsset.header.metallic = importedMaterial.metallic;
	materialAsset.header.roughness = importedMaterial.roughness;
	materialAsset.header.f0 = importedMaterial.f0;
	materialAsset.header.subsurfaceColor = importedMaterial.subsurfaceColor;
	materialAsset.header.subsurfaceStrength = importedMaterial.subsurfaceStrength;
	materialAsset.header.alphaCutoff = importedMaterial.alphaCutoff;
	materialAsset.header.emissiveColor = importedMaterial.emissiveColor;
	materialAsset.header.doubleSided = importedMaterial.bDoubleSided ? 1u : 0u;

	for (const ImportedTextureSource& textureSource : importedMaterial.textureSources)
	{
		const TextureCookRequest request = BuildTextureCookRequest(textureSource);
		materialAsset.textureReferences.push_back({BuildCookedTextureReferencePath(request.outputPath), request.policy.textureGroup, textureSource.mapping});
	}

	return materialAsset;
}

std::vector<CookedMaterialAssetBuild> MaterialCooker::BuildMaterialAssets(std::span<const ImportedMaterial> materials, std::string_view sceneAssetId)
{
	std::vector<CookedMaterialAssetBuild> assets;
	assets.reserve(materials.size());

	for (std::size_t materialIndex = 0; materialIndex < materials.size(); ++materialIndex)
	{
		assets.push_back(BuildMaterialAsset(materials[materialIndex], sceneAssetId, materialIndex));
	}

	return assets;
}
