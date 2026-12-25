// Resolves where a product keeps its per-user state; each system names its own files and folders beneath that root.

#pragma once

#include "Assets/Public/AssetsAPI.h"

#include <filesystem>

namespace Filesystem
{
	// Process-lifetime root for the current workspace and project.
	SPARKLE_ASSETS_API const std::filesystem::path& GetUserStateRootPath();

	SPARKLE_ASSETS_API std::filesystem::path ResolveLauncherStateRoot(const std::filesystem::path& workspaceRoot);
}
