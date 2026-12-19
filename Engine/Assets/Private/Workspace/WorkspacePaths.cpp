#include "Assets/Public/Workspace/WorkspacePaths.h"
#include "Assets/Public/Cooked/CookedAssetPaths.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Diagnostics/Logger.h"
#include "Assets/Public/Workspace/ProductUserStatePaths.h"
#include "Core/Public/Paths/PathUtils.h"

namespace Filesystem
{
	struct ContentPaths final
	{
		std::filesystem::path Workspace;
		std::filesystem::path Project;
		std::filesystem::path Cooked;
	};

	static ContentPaths CreateContentPaths(const std::filesystem::path& workspaceRoot, const std::filesystem::path& projectRoot, const std::filesystem::path& cookedRoot)
	{
		const bool bHasProjectLayout = !workspaceRoot.empty() && !projectRoot.empty();
		if (!bHasProjectLayout || cookedRoot.empty())
		{
			throw Diagnostics::Error("Initialize content paths before accessing the product layout.");
		}
		return {workspaceRoot, projectRoot, cookedRoot};
	}

	static const ContentPaths& GetContentPaths(const std::filesystem::path& workspaceRoot = {}, const std::filesystem::path& projectRoot = {}, const std::filesystem::path& cookedRoot = {})
	{
		static const ContentPaths state = CreateContentPaths(workspaceRoot, projectRoot, cookedRoot);
		return state;
	}

	const std::filesystem::path& GetWorkspaceRootPath()
	{
		return GetContentPaths().Workspace;
	}

	const std::filesystem::path& GetProjectPath()
	{
		return GetContentPaths().Project;
	}

	std::filesystem::path GetEnginePath()
	{
		return GetContentPaths().Workspace / "Engine";
	}

	const std::filesystem::path& GetCookedAssetRootPath()
	{
		return GetContentPaths().Cooked;
	}

	void InitializeContentPaths(const std::filesystem::path& workspaceRoot, const std::filesystem::path& projectRoot, const std::filesystem::path& cookedRoot)
	{
		const auto root = Paths::Normalize(workspaceRoot);
		const auto cooked = Paths::Normalize(cookedRoot);
		const auto project = projectRoot.lexically_normal();
		const auto& state = GetContentPaths(root, project, cooked);
		const bool bSameWorkspaceAndProject = state.Workspace == root && state.Project == project;
		if (!bSameWorkspaceAndProject || state.Cooked != cooked)
		{
			throw Diagnostics::Error("Content paths were already initialized for a different layout.");
		}
		try
		{
			Logging::ConfigureFileLogging(GetProductUserStatePaths().LogsRoot);
		}
		catch (const std::exception&)
		{
			// The console and debugger remain available when user state is unavailable.
		}
	}
}
