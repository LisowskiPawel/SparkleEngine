#pragma once

#include "Assets/Public/AssetsAPI.h"

#include <filesystem>

namespace Filesystem
{
	struct ProductUserStatePaths final
	{
		std::filesystem::path SettingsRoot;
		std::filesystem::path LogsRoot;
		std::filesystem::path CapturesRoot;
		std::filesystem::path CrashesRoot;
	};

	// Returns process-lifetime paths for the current product.
	SPARKLE_ASSETS_API const ProductUserStatePaths& GetProductUserStatePaths();

	SPARKLE_ASSETS_API std::filesystem::path ResolveLauncherStateRoot(const std::filesystem::path& workspaceRoot);
}
