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
		for (char& character : pathKey)
		{
			character = static_cast<char>(std::tolower(static_cast<unsigned char>(character)));
		}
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

	static ProductUserStatePaths ResolveCurrentProductUserStatePaths()
	{
		const auto workspaceState = ResolveWorkspaceUserStatePaths(GetWorkspaceRootPath());
		const auto root = Paths::Normalize(workspaceState.DevelopmentProductsRoot / GetProjectPath().filename());

		return ProductUserStatePaths{.Root = root, .SettingsRoot = root / "Settings", .LogsRoot = root / "Logs", .CapturesRoot = root / "Captures", .CrashesRoot = root / "Crashes"};
	}

	WorkspaceUserStatePaths ResolveWorkspaceUserStatePaths(const std::filesystem::path& workspaceRoot)
	{
		const std::filesystem::path root = ResolveSparkleUserStateRoot();
		const std::string workspaceKey = MakeWorkspaceStateKey(workspaceRoot);
		return WorkspaceUserStatePaths{.DevelopmentProductsRoot = root / "Development" / workspaceKey, .LauncherRoot = root / "LauncherState" / workspaceKey};
	}

	const ProductUserStatePaths& GetProductUserStatePaths()
	{
		static const ProductUserStatePaths paths = ResolveCurrentProductUserStatePaths();
		return paths;
	}
}
