#pragma once

#include "Assets/Public/AssetsAPI.h"

#include <filesystem>

namespace Filesystem
{
	struct WorkspaceUserStatePaths final
	{
		std::filesystem::path DevelopmentProductsRoot;
		std::filesystem::path LauncherRoot;
	};

	SPARKLE_ASSETS_API WorkspaceUserStatePaths ResolveWorkspaceUserStatePaths(const std::filesystem::path& workspaceRoot);
}
