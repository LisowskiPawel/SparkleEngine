#pragma once

#include "Assets/Public/AssetsAPI.h"

#include <cstdint>
#include <filesystem>
#include <optional>

namespace Filesystem
{
	// Cooked product paths
	SPARKLE_ASSETS_API const std::filesystem::path& GetCookedAssetRootPath();
	SPARKLE_ASSETS_API std::filesystem::path GetCookedShaderRootPath();
	SPARKLE_ASSETS_API std::filesystem::path GetCookedShaderSymbolsRootPath();
	SPARKLE_ASSETS_API std::filesystem::path GetGlobalShaderMapPath();
	SPARKLE_ASSETS_API std::filesystem::path GetCookedShaderLibraryPath();
	SPARKLE_ASSETS_API std::filesystem::path GetCookedTextureRootPath();
	SPARKLE_ASSETS_API std::filesystem::path BuildGlobalShaderMapPath(const std::filesystem::path& cookedShaderRootPath);
	SPARKLE_ASSETS_API std::filesystem::path BuildCookedShaderLibraryPath(const std::filesystem::path& cookedShaderRootPath);

	// Runtime texture lookup accepts .stex products only and never searches source assets.
	SPARKLE_ASSETS_API std::optional<std::filesystem::path> ResolveCookedTexturePath(const std::filesystem::path& inputPath);
}

namespace Paths
{
	SPARKLE_ASSETS_API bool IsSceneAssetName(const std::filesystem::path& path);
	SPARKLE_ASSETS_API std::filesystem::path CookedSceneAsset(const std::filesystem::path& sceneAsset);
	SPARKLE_ASSETS_API std::filesystem::path CookedMeshAsset(std::uint64_t meshAssetId);
	SPARKLE_ASSETS_API std::filesystem::path CookedMaterialAsset(std::uint64_t materialAssetId);
	SPARKLE_ASSETS_API std::filesystem::path CookedSkeletonAsset(std::uint64_t skeletonAssetId);
	SPARKLE_ASSETS_API std::filesystem::path CookedAnimationAsset(std::uint64_t animationAssetId);
}
