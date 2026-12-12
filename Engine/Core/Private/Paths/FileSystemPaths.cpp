#include "PCH.h"

#include "Core/Public/Paths/FileSystemPaths.h"

#include "FileSystemPathState.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Paths/CookedAssetPaths.h"
#include "Core/Public/Paths/PathUtils.h"

namespace Filesystem
{
	static FileSystemPathState CreateContentPaths(const std::filesystem::path& workspaceRoot, const std::filesystem::path& cookedRoot)
	{
		FileSystemPathState state;
		state.workspacePath = workspaceRoot.empty() ? ResolveWorkspaceRootPath() : workspaceRoot;
		state.projectPath = ShowcaseDirectory(state.workspacePath);
		state.enginePath = state.workspacePath / "Engine";
		state.cookedAssetRootPath = cookedRoot.empty() ? ShowcaseCookedDirectory(ResolveArtifactRootPath(state.workspacePath) / "dev") : cookedRoot;
		state.cookedShaderRootPath = state.cookedAssetRootPath / "Shaders";
		state.globalShaderMapPath = BuildGlobalShaderMapPath(state.cookedShaderRootPath);
		state.cookedShaderLibraryPath = BuildCookedShaderLibraryPath(state.cookedShaderRootPath);
		state.cookedTextureRootPath = state.cookedAssetRootPath / "Textures";
		state.cookedMeshRootPath = state.cookedAssetRootPath / "Meshes";
		state.cookedMaterialRootPath = state.cookedAssetRootPath / "Materials";
		state.cookedSkeletonRootPath = state.cookedAssetRootPath / "Skeletons";
		state.cookedAnimationRootPath = state.cookedAssetRootPath / "Animations";
		return state;
	}

	const FileSystemPathState& GetFileSystemPathState(const std::filesystem::path& normalizedWorkspaceRoot, const std::filesystem::path& normalizedCookedRoot)
	{
		static const FileSystemPathState state = CreateContentPaths(normalizedWorkspaceRoot, normalizedCookedRoot);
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

	void InitializeContentPaths(const std::filesystem::path& workspaceRoot, const std::filesystem::path& cookedRoot)
	{
		const auto root = Paths::Normalize(workspaceRoot);
		const auto cooked = Paths::Normalize(cookedRoot);
		const auto& state = GetFileSystemPathState(root, cooked);
		const bool bWorkspaceChanged = state.workspacePath != root;
		const bool bCookedOverrideChanged = !cooked.empty() && state.cookedAssetRootPath != cooked;
		if (bWorkspaceChanged || bCookedOverrideChanged)
		{
			throw Diagnostics::Error("Content paths were already initialized for a different layout.");
		}
	}
}
