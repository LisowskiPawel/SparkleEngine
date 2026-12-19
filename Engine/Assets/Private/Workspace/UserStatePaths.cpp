#include "Core/Public/Strings/StringUtils.h"
#include "Core/Public/Hash/HashUtils.h"
#include "Assets/Public/Workspace/ProductUserStatePaths.h"
#include "Assets/Public/Workspace/WorkspaceUserStatePaths.h"

#include "Assets/Public/Workspace/WorkspacePaths.h"
#include "Core/Public/Paths/PathUtils.h"

#include <cstdint>
#include <format>
#include <stdexcept>

#include <Windows.h>
#include <ShlObj.h>
#include <string>

namespace Filesystem
{
	static std::filesystem::path ResolveSparkleUserStateRoot()
	{
		PWSTR knownFolderPath = nullptr;
		const HRESULT folderResult = SHGetKnownFolderPath(FOLDERID_LocalAppData, KF_FLAG_DEFAULT, nullptr, &knownFolderPath);
		const std::unique_ptr<wchar_t, decltype(&CoTaskMemFree)> localAppData(knownFolderPath, &CoTaskMemFree);
		if (FAILED(folderResult))
		{
			throw std::runtime_error("Cannot resolve Windows LocalAppData for Sparkle per-user state.");
		}
		return std::filesystem::path(localAppData.get()) / "SparkleEngine";
	}

	static std::string MakeWorkspaceStateKey(const std::filesystem::path& workspaceRoot)
	{
		const std::filesystem::path normalizedRoot = Paths::Normalize(workspaceRoot);
		const auto pathKey = Strings::ToLowerCopy(Strings::ToNarrow(normalizedRoot.generic_wstring()));
		const std::uint64_t hash = Hash::Fnv1a64(pathKey);

		const std::string directoryName = Strings::ToNarrow(normalizedRoot.filename().wstring());
		std::string workspaceName = Paths::MakeSafePathComponent(directoryName);
		if (workspaceName.empty())
		{
			workspaceName = "Workspace";
		}

		return std::format("{}-{:016x}", workspaceName, hash);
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
