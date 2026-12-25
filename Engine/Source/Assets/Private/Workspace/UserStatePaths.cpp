// Resolves where a product keeps its per-user state; each system names its own files and folders beneath that root.

#include "Assets/Public/Workspace/UserStatePaths.h"

#include "Core/Public/Hash/FnvHash.h"
#include "Core/Public/Strings/StringUtils.h"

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

	std::filesystem::path ResolveLauncherStateRoot(const std::filesystem::path& workspaceRoot)
	{
		return ResolveSparkleUserStateRoot() / "LauncherState" / MakeWorkspaceStateKey(workspaceRoot);
	}

	static std::filesystem::path ResolveUserStateRoot()
	{
		const std::string workspaceKey = MakeWorkspaceStateKey(GetWorkspaceRootPath());
		const std::filesystem::path workspaceState = ResolveSparkleUserStateRoot() / "Development" / workspaceKey;
		return Paths::Normalize(workspaceState / GetProjectPath().filename());
	}

	const std::filesystem::path& GetUserStateRootPath()
	{
		static const std::filesystem::path root = ResolveUserStateRoot();
		return root;
	}
}
