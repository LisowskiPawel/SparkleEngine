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
		const bool bWorkspaceMarker = !root.empty() && std::filesystem::is_regular_file(root / ".sparkle", error);
		return bWorkspaceMarker;
	}

	static std::optional<std::filesystem::path> FindWorkspaceAncestor(const std::filesystem::path& start)
	{
		std::filesystem::path root = Paths::Normalize(start);
		while (!root.empty())
		{
			const bool bHasWorkspaceMarker = HasWorkspaceMarker(root);
			if (bHasWorkspaceMarker)
			{
				return root;
			}

			const bool bRootMatches = root == root.root_path();
			if (bRootMatches)
			{
				break;
			}

			root = root.parent_path();
		}

		return std::nullopt;
	}

	std::optional<std::filesystem::path> FindWorkspaceRoot(const std::filesystem::path& requestedRoot)
	{
		const bool bRequestedRootEmpty = requestedRoot.empty();
		if (!bRequestedRootEmpty)
		{
			std::filesystem::path root = Paths::Normalize(requestedRoot);
			const auto workspaceRoot = HasWorkspaceMarker(root) ? std::optional(std::move(root)) : std::nullopt;
			return workspaceRoot;
		}

		const auto executableDirectory = GetExecutableDirectory();
		{
			auto root = FindWorkspaceAncestor(executableDirectory);
			const bool bHasRoot = static_cast<bool>(root);
			if (bHasRoot)
			{
				return root;
			}
		}

		std::error_code error;
		const auto currentPath = std::filesystem::current_path(error);
		auto resolvedWorkspaceRoot = FindWorkspaceAncestor(currentPath);
		return resolvedWorkspaceRoot;
	}

	std::filesystem::path ResolveWorkspaceRootPath()
	{
		{
			const std::optional<std::filesystem::path> root = FindWorkspaceRoot();
			const bool bHasRoot = static_cast<bool>(root);
			if (bHasRoot)
			{
				return *root;
			}
		}

		std::error_code error;
		const std::filesystem::path workingDirectory = std::filesystem::current_path(error);
		const auto workspaceRootPath = error ? GetExecutableDirectory() : Paths::Normalize(workingDirectory);
		return workspaceRootPath;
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
			const bool bInvalidWorkspace = !bHasProjectLayout || requested.Cooked.empty();
			if (bInvalidWorkspace)
			{
				throw Diagnostics::Error("Initialize content paths before accessing the product layout.");
			}

			return std::move(requested);
		}();

		return state;
	}

	const std::filesystem::path& GetWorkspaceRootPath()
	{
		auto& workspaceRootPath = GetContentPaths().Workspace;
		return workspaceRootPath;
	}

	const std::filesystem::path& GetProjectPath()
	{
		auto& projectPath = GetContentPaths().Project;
		return projectPath;
	}

	std::filesystem::path GetEnginePath()
	{
		const auto enginePath = GetContentPaths().Workspace / "Engine";
		return enginePath;
	}

	const std::filesystem::path& GetCookedAssetRootPath()
	{
		auto& cookedAssetRootPath = GetContentPaths().Cooked;
		return cookedAssetRootPath;
	}

	void InitializeContentPaths(const std::filesystem::path& workspaceRoot, const std::filesystem::path& projectRoot, const std::filesystem::path& cookedRoot)
	{
		const ContentPaths requested{Paths::Normalize(workspaceRoot), projectRoot.lexically_normal(), Paths::Normalize(cookedRoot)};
		const bool bGetContentPathsDiffers = GetContentPaths(requested) != requested;
		if (bGetContentPathsDiffers)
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
