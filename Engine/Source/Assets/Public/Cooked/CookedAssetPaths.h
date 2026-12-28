// Names where cooked content lives on disk: the cooked root, its folders and the file of each asset.

#pragma once

#include "Assets/Public/AssetsAPI.h"

#include <cstdint>
#include <filesystem>
#include <optional>

namespace Filesystem
{
	SPARKLE_ASSETS_API const std::filesystem::path& GetCookedAssetRootPath();
	SPARKLE_ASSETS_API std::filesystem::path GetCookedShaderRootPath();
	SPARKLE_ASSETS_API std::filesystem::path GetCookedShaderSymbolsRootPath();
	SPARKLE_ASSETS_API std::filesystem::path GetCookedTextureRootPath();

	// A texture reference is a relative path to a cooked texture; it resolves only to a file that exists under the texture root.
	SPARKLE_ASSETS_API bool IsCookedTextureReference(const std::filesystem::path& reference);
	SPARKLE_ASSETS_API std::optional<std::filesystem::path> ResolveCookedTexturePath(const std::filesystem::path& reference);
}

namespace Paths
{
	// A scene asset name is a relative path without an extension.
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
