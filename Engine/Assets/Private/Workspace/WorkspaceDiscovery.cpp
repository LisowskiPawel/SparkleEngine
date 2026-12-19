#include "Assets/Public/Workspace/WorkspacePaths.h"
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
		auto root = Paths::Normalize(start);
		while (!root.empty())
		{
			if (HasWorkspaceMarker(root))
			{
				return root;
			}
			auto parent = root.parent_path();
			if (parent == root)
			{
				break;
			}
			root = std::move(parent);
		}
		return std::nullopt;
	}

	std::optional<std::filesystem::path> FindWorkspaceRoot(const std::filesystem::path& requestedRoot)
	{
		if (!requestedRoot.empty())
		{
			auto root = Paths::Normalize(requestedRoot);
			return HasWorkspaceMarker(root) ? std::optional(std::move(root)) : std::nullopt;
		}
		if (auto root = FindWorkspaceAncestor(GetExecutableDirectory()))
		{
			return root;
		}
		std::error_code error;
		return FindWorkspaceAncestor(std::filesystem::current_path(error));
	}

	std::filesystem::path ResolveWorkspaceRootPath()
	{
		if (auto root = FindWorkspaceRoot())
		{
			return *root;
		}
		std::error_code error;
		auto workingDirectory = std::filesystem::current_path(error);
		return error ? GetExecutableDirectory() : Paths::Normalize(workingDirectory);
	}
}
