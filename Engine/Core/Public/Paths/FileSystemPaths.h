#pragma once

#include "Core/Public/CoreAPI.h"

#include <filesystem>
#include <optional>
#include <string_view>

namespace Filesystem
{
	inline constexpr std::string_view kShowcaseName = "Showcase";

	// An explicit layout wins. Otherwise prefer the executable's layout to the working directory.
	SPARKLE_CORE_API std::optional<std::filesystem::path> FindWorkspaceRoot(const std::filesystem::path& requestedRoot = {});
	SPARKLE_CORE_API std::filesystem::path ResolveWorkspaceRootPath();
	SPARKLE_CORE_API std::filesystem::path ResolveArtifactRootPath(const std::filesystem::path& workspaceRoot);
	SPARKLE_CORE_API std::filesystem::path ResolveArtifactRootPath(const std::filesystem::path& workspaceRoot, std::string_view variant);
	// The relative Showcase directory is the same under the workspace and the built product tree.
	SPARKLE_CORE_API std::filesystem::path ShowcaseDirectory(const std::filesystem::path& layoutRoot);

	SPARKLE_CORE_API std::filesystem::path GetExecutablePath();
	SPARKLE_CORE_API std::filesystem::path GetExecutableDirectory();

	// Hosts with overrides initialize before starting workers or reading process content paths.
	SPARKLE_CORE_API void InitializeContentPaths(const std::filesystem::path& workspaceRoot, const std::filesystem::path& cookedRoot = {});
	SPARKLE_CORE_API const std::filesystem::path& GetWorkspaceRootPath();
	SPARKLE_CORE_API const std::filesystem::path& GetProjectPath();
	SPARKLE_CORE_API const std::filesystem::path& GetEnginePath();
}
