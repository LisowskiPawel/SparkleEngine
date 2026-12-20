#include "Assets/Public/Workspace/WorkspacePaths.h"
#include "Assets/Public/Cooked/CookedAssetPaths.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Diagnostics/Logger.h"
#include "Assets/Public/Workspace/ProductUserStatePaths.h"
#include "Core/Public/Paths/PathUtils.h"

#include <utility>

namespace Filesystem
{
	struct ContentPaths final
	{
		std::filesystem::path Workspace;
		std::filesystem::path Project;
		std::filesystem::path Cooked;

		bool operator==(const ContentPaths&) const = default;
	};

	static const ContentPaths& GetContentPaths(ContentPaths requested = {})
	{
		static const ContentPaths state = [&requested]
		{
			const bool bHasProjectLayout = !requested.Workspace.empty() && !requested.Project.empty();
			if (!bHasProjectLayout || requested.Cooked.empty())
			{
				throw Diagnostics::Error("Initialize content paths before accessing the product layout.");
			}
			return std::move(requested);
		}();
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
		const ContentPaths requested{Paths::Normalize(workspaceRoot), projectRoot.lexically_normal(), Paths::Normalize(cookedRoot)};
		if (GetContentPaths(requested) != requested)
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
