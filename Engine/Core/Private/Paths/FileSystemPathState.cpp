#include "PCH.h"

#include "FileSystemPathState.h"
#include "Core/Public/Paths/CookedAssetPaths.h"
#include "Core/Public/Paths/FileSystemPaths.h"
#include "Core/Public/Paths/PathUtils.h"

namespace Filesystem
{
	static FileSystemPathState CreateFileSystemPathState(const std::filesystem::path& workspaceRoot, const std::filesystem::path& cookedRoot)
	{
		FileSystemPathState state;
		state.workspacePath = workspaceRoot.empty() ? ResolveWorkspaceRootPath() : Paths::Normalize(workspaceRoot);
		state.projectPath = ShowcaseDirectory(state.workspacePath);
		state.enginePath = state.workspacePath / "Engine";
		const auto defaultCookedRoot = ShowcaseCookedDirectory(ResolveArtifactRootPath(state.workspacePath) / "dev");
		state.cookedAssetRootPath = cookedRoot.empty() ? defaultCookedRoot : Paths::Normalize(cookedRoot);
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

	const FileSystemPathState& GetFileSystemPathState(const std::filesystem::path& workspaceRoot, const std::filesystem::path& cookedRoot)
	{
		static const FileSystemPathState state = CreateFileSystemPathState(workspaceRoot, cookedRoot);
		return state;
	}
}
