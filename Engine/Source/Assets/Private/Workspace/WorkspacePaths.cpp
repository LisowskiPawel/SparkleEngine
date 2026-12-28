// Locates the workspace a product runs from and the project and engine folders inside it.

#include "Assets/Public/Workspace/WorkspacePaths.h"

#include "Assets/Public/Cooked/CookedAssetPaths.h"
#include "Assets/Public/Workspace/UserStatePaths.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Diagnostics/Logger.h"
#include "Core/Public/Paths/ExecutablePaths.h"
#include "Core/Public/Paths/PathUtils.h"

#include <system_error>
#include <utility>

namespace Filesystem
{
	static bool HasWorkspaceMarker(const std::filesystem::path& root)
	{
		std::error_code error;
		return !root.empty() && std::filesystem::is_regular_file(root / ".sparkle", error);
	}

	static std::optional<std::filesystem::path> FindWorkspaceAncestor(const std::filesystem::path& start)
	{
		std::filesystem::path root = Paths::Normalize(start);
		while (!root.empty())
		{
			if (HasWorkspaceMarker(root))
			{
				return root;
			}
			if (root == root.root_path())
			{
				break;
			}
			root = root.parent_path();
		}
		return std::nullopt;
	}

	std::optional<std::filesystem::path> FindWorkspaceRoot(const std::filesystem::path& requestedRoot)
	{
		if (!requestedRoot.empty())
		{
			std::filesystem::path root = Paths::Normalize(requestedRoot);
			return HasWorkspaceMarker(root) ? std::optional(std::move(root)) : std::nullopt;
		}
		if (std::optional<std::filesystem::path> root = FindWorkspaceAncestor(GetExecutableDirectory()))
		{
			return root;
		}
		std::error_code error;
		return FindWorkspaceAncestor(std::filesystem::current_path(error));
	}

	std::filesystem::path ResolveWorkspaceRootPath()
	{
		if (const std::optional<std::filesystem::path> root = FindWorkspaceRoot())
		{
			return *root;
		}
		std::error_code error;
		const std::filesystem::path workingDirectory = std::filesystem::current_path(error);
		return error ? GetExecutableDirectory() : Paths::Normalize(workingDirectory);
	}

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
			Logging::ConfigureFileLogging(GetUserStateRootPath() / "Logs");
		}
		catch (const std::exception&)
		{
			// The console and debugger remain available when user state is unavailable.
		}
	}
}
