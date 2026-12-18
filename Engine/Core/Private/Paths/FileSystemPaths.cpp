#include "PCH.h"

#include "Core/Public/Paths/FileSystemPaths.h"

#include "FileSystemPathState.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Paths/CookedAssetPaths.h"
#include "Core/Public/Paths/PathUtils.h"

namespace Filesystem
{
	static FileSystemPathState CreateContentPaths(const std::filesystem::path& workspaceRoot, const std::filesystem::path& projectRoot, const std::filesystem::path& cookedRoot)
	{
		if (workspaceRoot.empty() || projectRoot.empty() || cookedRoot.empty())
		{
			throw Diagnostics::Error("Initialize content paths before accessing the product layout.");
		}
		FileSystemPathState state;
		state.workspacePath = workspaceRoot;
		state.projectPath = projectRoot;
		state.enginePath = state.workspacePath / "Engine";
		state.cookedAssetRootPath = cookedRoot;
		state.cookedShaderRootPath = state.cookedAssetRootPath / "Shaders";
		state.globalShaderMapPath = BuildGlobalShaderMapPath(state.cookedShaderRootPath);
		state.cookedShaderLibraryPath = BuildCookedShaderLibraryPath(state.cookedShaderRootPath);
		state.cookedTextureRootPath = state.cookedAssetRootPath / "Textures";
		return state;
	}

	const FileSystemPathState& GetFileSystemPathState(const std::filesystem::path& workspaceRoot, const std::filesystem::path& projectRoot, const std::filesystem::path& cookedRoot)
	{
		static const FileSystemPathState state = CreateContentPaths(workspaceRoot, projectRoot, cookedRoot);
		return state;
	}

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

	void InitializeContentPaths(const std::filesystem::path& workspaceRoot, const std::filesystem::path& projectRoot, const std::filesystem::path& cookedRoot)
	{
		const auto root = Paths::Normalize(workspaceRoot);
		const auto cooked = Paths::Normalize(cookedRoot);
		const auto project = projectRoot.lexically_normal();
		const auto& state = GetFileSystemPathState(root, project, cooked);
		if (state.workspacePath != root || state.projectPath != project || state.cookedAssetRootPath != cooked)
		{
			throw Diagnostics::Error("Content paths were already initialized for a different layout.");
		}
	}
}
