// Resolves where a product keeps its per-user state; each system names its own files and folders beneath that root.

#pragma once

#include "Assets/Public/AssetsAPI.h"

#include <filesystem>
#include <string_view>

namespace Filesystem
{
	// Process-lifetime root for the current workspace and project.
	SPARKLE_ASSETS_API const std::filesystem::path& GetUserStateRootPath();

	// The root of one product's state for a workspace, for products that run before a project is selected.
	SPARKLE_ASSETS_API std::filesystem::path ResolveWorkspaceStateRoot(std::string_view product, const std::filesystem::path& workspaceRoot);
}
