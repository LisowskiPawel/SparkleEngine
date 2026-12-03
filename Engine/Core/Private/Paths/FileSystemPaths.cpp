#include "PCH.h"

#include "Core/Public/Paths/FileSystemPaths.h"

#include "FileSystemPathState.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Paths/PathUtils.h"

namespace Filesystem
{
	const std::filesystem::path& GetWorkspaceRootPath()
	{
		return GetFileSystemPathState().workspacePath;
	}

	const std::filesystem::path& GetProjectPath()
	{
		return GetFileSystemPathState().projectPath;
	}

	const std::filesystem::path& GetEnginePath()
	{
		return GetFileSystemPathState().enginePath;
	}

	void InitializeContentPaths(const std::filesystem::path& workspaceRoot, const std::filesystem::path& cookedRoot)
	{
		const auto root = Paths::Normalize(workspaceRoot);
		const auto cooked = Paths::Normalize(cookedRoot);
		const auto& state = GetFileSystemPathState(root, cooked);
		if (state.workspacePath != root || (!cooked.empty() && state.cookedAssetRootPath != cooked))
		{
			throw Diagnostics::Error("Content paths were already initialized for a different layout.");
		}
	}
}
