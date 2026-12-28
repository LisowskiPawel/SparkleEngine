// Locates the workspace a product runs from and the project and engine folders inside it.

#pragma once

#include "Assets/Public/AssetsAPI.h"

#include <filesystem>
#include <optional>

namespace Filesystem
{
	// An explicit layout wins. Otherwise prefer the executable's layout to the working directory.
	SPARKLE_ASSETS_API std::optional<std::filesystem::path> FindWorkspaceRoot(const std::filesystem::path& requestedRoot = {});
	SPARKLE_ASSETS_API std::filesystem::path ResolveWorkspaceRootPath();

	// Hosts establish the layout before worker startup. The executable supplies the product layout.
	SPARKLE_ASSETS_API void InitializeContentPaths(const std::filesystem::path& workspaceRoot, const std::filesystem::path& projectRoot, const std::filesystem::path& cookedRoot);

	SPARKLE_ASSETS_API const std::filesystem::path& GetWorkspaceRootPath();
	SPARKLE_ASSETS_API const std::filesystem::path& GetProjectPath();
	SPARKLE_ASSETS_API std::filesystem::path GetEnginePath();
}
