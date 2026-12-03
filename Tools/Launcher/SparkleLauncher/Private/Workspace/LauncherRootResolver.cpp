#include "Workspace/LauncherRootResolver.h"

#include "Core/Public/Paths/FileSystemPaths.h"

namespace SparkleLauncher
{
	std::optional<std::filesystem::path> TryResolveLauncherRoot(const std::filesystem::path& requestedRoot, std::string& outErrorMessage)
	{
		auto root = Filesystem::FindWorkspaceRoot(requestedRoot);
		if (!root)
		{
			outErrorMessage = requestedRoot.empty() ? "Sparkle workspace not found. Start Launcher from a Sparkle workspace or pass --root <workspace-root>."
			                                        : "Sparkle workspace marker was not found at: " + requestedRoot.string();
		}
		return root;
	}
}
