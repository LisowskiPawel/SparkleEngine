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
	SPARKLE_ASSETS_API std::filesystem::path GetGlobalShaderMapPath(const std::filesystem::path& shaderRoot = GetCookedShaderRootPath());
	SPARKLE_ASSETS_API std::filesystem::path GetCookedShaderLibraryPath(const std::filesystem::path& shaderRoot = GetCookedShaderRootPath());
	SPARKLE_ASSETS_API std::filesystem::path GetCookedTextureRootPath();

	// Runtime texture lookup accepts .stex products only and never searches source assets.
	SPARKLE_ASSETS_API std::optional<std::filesystem::path> ResolveCookedTexturePath(const std::filesystem::path& inputPath);
}

namespace Paths
{
	SPARKLE_ASSETS_API bool IsSceneAssetName(const std::filesystem::path& path);
	SPARKLE_ASSETS_API std::filesystem::path CookedSceneAsset(const std::filesystem::path& sceneAsset, const std::filesystem::path& cookedRoot = Filesystem::GetCookedAssetRootPath());

	enum class CookedResourceKind : std::uint8_t
	{
		Mesh,
		Material,
		Skeleton,
		Animation,
	};

	SPARKLE_ASSETS_API std::filesystem::path CookedResource(CookedResourceKind kind, std::uint64_t id, const std::filesystem::path& cookedRoot = Filesystem::GetCookedAssetRootPath());
}
