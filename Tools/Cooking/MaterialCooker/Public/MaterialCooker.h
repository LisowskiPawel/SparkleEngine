#pragma once

#include <filesystem>
#include <span>
#include <string_view>
#include <vector>

struct CookedMaterialAssetBuild;
struct ImportedMaterial;
struct TextureCookRequest;

namespace MaterialCooker
{
	std::vector<CookedMaterialAssetBuild> BuildMaterialAssets(std::span<const ImportedMaterial> materials, std::string_view sceneAssetId);
	std::vector<TextureCookRequest> CollectTextureCookRequests(std::span<const ImportedMaterial> materials);
	void WriteMaterialAsset(const CookedMaterialAssetBuild& materialAsset, const std::filesystem::path& outputPath);
}
