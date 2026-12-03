#include "PCH.h"

#include "Core/Public/Strings/StringUtils.h"
#include "Core/Public/Hash/HashUtils.h"
#include "Core/Public/Paths/ProductUserStatePaths.h"
#include "Core/Public/Paths/WorkspaceUserStatePaths.h"

#include "Core/Public/Paths/FileSystemPaths.h"
#include "Core/Public/Paths/PathUtils.h"
#include "UserStatePaths.h"

#include <cctype>
#include <cstdint>
#include <iomanip>
#include <sstream>
#include <string>

namespace Filesystem
{
	static std::string MakeWorkspaceStateKey(const std::filesystem::path& workspaceRoot)
	{
		const std::filesystem::path normalizedRoot = Paths::Normalize(workspaceRoot);
		std::string pathKey = Strings::ToNarrow(normalizedRoot.generic_wstring());
#if defined(_WIN32)
		for (char& character : pathKey)
		{
			character = static_cast<char>(std::tolower(static_cast<unsigned char>(character)));
		}
#endif
		const std::uint64_t hash = Hash::Fnv1a64(pathKey);

		const std::string directoryName = Strings::ToNarrow(normalizedRoot.filename().wstring());
		std::string workspaceName = Paths::MakeSafePathComponent(directoryName);
		if (workspaceName.empty())
		{
			workspaceName = "Workspace";
		}

		std::ostringstream result;
		result << workspaceName << '-' << std::hex << std::setfill('0') << std::setw(16) << hash;
		return result.str();
	}

	static ProductUserStatePaths BuildProductUserStatePaths(const std::filesystem::path& root)
	{
		const std::filesystem::path normalizedRoot = Paths::Normalize(root);

		return ProductUserStatePaths{
		    .Root = normalizedRoot,
		    .SettingsRoot = normalizedRoot / "Settings",
		    .LogsRoot = normalizedRoot / "Logs",
		    .CapturesRoot = normalizedRoot / "Captures",
		    .CrashesRoot = normalizedRoot / "Crashes"};
	}

	WorkspaceUserStatePaths ResolveWorkspaceUserStatePaths(const std::filesystem::path& workspaceRoot)
	{
		const std::filesystem::path root = ResolveSparkleUserStateRoot();
		const std::string workspaceKey = MakeWorkspaceStateKey(workspaceRoot);
		return WorkspaceUserStatePaths{.DevelopmentProductsRoot = root / "Development" / workspaceKey, .LauncherRoot = root / "LauncherState" / workspaceKey};
	}

	ProductUserStatePaths ResolveCurrentProductUserStatePaths()
	{
		const auto workspaceState = ResolveWorkspaceUserStatePaths(GetWorkspaceRootPath());
		return BuildProductUserStatePaths(workspaceState.DevelopmentProductsRoot / kShowcaseName);
	}
}
