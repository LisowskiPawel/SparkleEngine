#pragma once

#include "Core/Public/CoreAPI.h"

#include <filesystem>
#include <optional>

namespace Filesystem
{
	// An explicit layout wins. Otherwise prefer the executable's layout to the working directory.
	SPARKLE_CORE_API std::optional<std::filesystem::path> FindWorkspaceRoot(const std::filesystem::path& requestedRoot = {});
	SPARKLE_CORE_API std::filesystem::path ResolveWorkspaceRootPath();

	SPARKLE_CORE_API std::filesystem::path GetExecutablePath();
	SPARKLE_CORE_API std::filesystem::path GetExecutableDirectory();

	// Hosts establish the layout before worker startup. The executable supplies the product layout.
	SPARKLE_CORE_API void InitializeContentPaths(const std::filesystem::path& workspaceRoot, const std::filesystem::path& projectRoot, const std::filesystem::path& cookedRoot);
	SPARKLE_CORE_API const std::filesystem::path& GetWorkspaceRootPath();
	SPARKLE_CORE_API const std::filesystem::path& GetProjectPath();
	SPARKLE_CORE_API const std::filesystem::path& GetEnginePath();
}
