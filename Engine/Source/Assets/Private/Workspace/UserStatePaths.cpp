// Resolves where a product keeps its per-user state; each system names its own files and folders beneath that root.

#include "Assets/Public/Workspace/UserStatePaths.h"

#include "Assets/Public/Workspace/WorkspacePaths.h"
#include "Core/Public/Hash/FnvHash.h"
#include "Core/Public/Paths/PathUtils.h"
#include "Core/Public/Strings/StringUtils.h"

#include <cstdint>
#include <format>
#include <stdexcept>
#include <string>

#include <Windows.h>
#include <ShlObj.h>

namespace Filesystem
{
	static std::filesystem::path ResolveEngineStateRoot()
	{
		PWSTR knownFolderPath = nullptr;
		const HRESULT folderResult = SHGetKnownFolderPath(FOLDERID_LocalAppData, KF_FLAG_DEFAULT, nullptr, &knownFolderPath);
		const std::unique_ptr<wchar_t, decltype(&CoTaskMemFree)> localAppData(knownFolderPath, &CoTaskMemFree);
		const bool bFolderResultFailed = FAILED(folderResult);
		if (bFolderResultFailed)
		{
			throw std::runtime_error("Cannot resolve Windows LocalAppData for Sparkle per-user state.");
		}

		const auto localAppDataPointer = localAppData.get();
		const auto engineStateRoot = std::filesystem::path(localAppDataPointer) / "SparkleEngine";
		return engineStateRoot;
	}

	// Two checkouts with the same folder name keep separate state: the key carries a hash of the whole path.
	static std::string MakeWorkspaceStateKey(const std::filesystem::path& workspaceRoot)
	{
		const std::filesystem::path normalizedRoot = Paths::Normalize(workspaceRoot);
		const std::string normalizedRootText = Strings::ToNarrow(normalizedRoot.generic_wstring());
		const std::string pathKey = Strings::ToLowerCopy(normalizedRootText);
		const std::uint64_t hash = Hash::Fnv1a64(pathKey);

		const std::string directoryName = Strings::ToNarrow(normalizedRoot.filename().wstring());
		std::string workspaceName = Paths::MakeSafePathComponent(directoryName);
		const bool bWorkspaceNameEmpty = workspaceName.empty();
		if (bWorkspaceNameEmpty)
		{
			workspaceName = "Workspace";
		}

		auto workspaceStateKey = std::format("{}-{:016x}", workspaceName, hash);
		return workspaceStateKey;
	}

	std::filesystem::path ResolveWorkspaceStateRoot(std::string_view product, const std::filesystem::path& workspaceRoot)
	{
		const auto workspaceStateRoot = ResolveEngineStateRoot() / product / MakeWorkspaceStateKey(workspaceRoot);
		return workspaceStateRoot;
	}

	const std::filesystem::path& GetUserStateRootPath()
	{
		static const std::filesystem::path root = []
		{
			const auto& workspace = GetWorkspaceRootPath();
			const auto development = ResolveWorkspaceStateRoot("Development", workspace);
			const auto project = development / GetProjectPath().filename();
			auto result = Paths::Normalize(project);
			return result;
		}();

		return root;
	}
}
