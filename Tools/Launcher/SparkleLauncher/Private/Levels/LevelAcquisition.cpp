// Acquires source assets for one level without modifying authored project files.

#include "Levels/LevelAcquisition.h"

#include "Assets/Public/Workspace/UserStatePaths.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Process/ChildProcess.h"
#include "Core/Public/Strings/StringUtils.h"
#include "Levels/LevelCatalog.h"
#include "ToolSupport/Public/ToolOutputPaths.h"

#include <QtCore/QStandardPaths>

#include <algorithm>
#include <ranges>

static QString FindCMakeExecutable()
{
	const QString installed = QStandardPaths::findExecutable("cmake");
	if (!installed.isEmpty())
	{
		return installed;
	}
	const QString configured = qEnvironmentVariable("SPARKLE_CMAKE_EXE");
	return configured.isEmpty() ? qEnvironmentVariable("ProgramFiles") + "/CMake/bin/cmake.exe" : configured;
}

static void RunStep(const Process::ChildProcessRequest& process, std::string_view missingProgram, std::string_view failure)
{
	const Process::ChildProcessResult result = Process::RunChildProcess(process);
	if (result.Succeeded())
	{
		return;
	}
	if (result.bExecutableNotFound)
	{
		throw Diagnostics::Error(std::string(missingProgram));
	}
	constexpr std::size_t shownCharacters = 2000;
	const std::string& output = result.CapturedOutput;
	const std::string outputTail = output.substr(output.size() - std::min(output.size(), shownCharacters));
	throw Diagnostics::Error(output.empty() ? std::string(failure) + " " + result.FailureReason : outputTail);
}

static void AcquirePack(const std::filesystem::path& workspace, const AssetPack& pack, const std::string& localUrl, std::stop_token stop)
{
	const std::filesystem::path cacheRoot = Filesystem::ResolveWorkspaceStateRoot("LauncherState", workspace) / "ContentArchives" / SparkleTools::kShowcaseName;
	const std::filesystem::path syncScript = workspace / kAssetSyncScript;

	Process::ChildProcessRequest process;
	process.WorkingDirectory = workspace;
	process.ExecutablePath = FindCMakeExecutable().toStdWString();
	process.Cancellation = stop;
	process.Arguments = {
		"-DSPARKLE_LOCAL_URL=" + localUrl,
		"-DSPARKLE_PACK_MANIFEST=" + Strings::ToNarrow(pack.manifestPath.generic_wstring()),
		"-DSPARKLE_PACK_CACHE_ROOT=" + Strings::ToNarrow(cacheRoot.generic_wstring()),
		"-DSPARKLE_PACK_EXTRACT_ROOT=" + Strings::ToNarrow(pack.rootPath.generic_wstring()),
		"-DSPARKLE_PACK_REQUIRED_RELATIVE=" + Strings::ToNarrow(pack.requiredRelativePath.generic_wstring()),
		"-P",
		Strings::ToNarrow(syncScript.generic_wstring()),
	};

	RunStep(process, "Install CMake for asset pack downloads or set SPARKLE_CMAKE_EXE.", "Asset pack acquisition failed.");
}

void SyncLevel(const std::filesystem::path& workspace, const std::string& levelId, std::stop_token stop, const std::string& localUrl)
{
	const LauncherLevel level = LoadLauncherLevel(workspace, levelId);
	// Install supporting packs first. The primary scene makes a level eligible for cooking.
	for (const AssetPack& pack : level.assetPacks | std::views::reverse)
	{
		if (pack.bMissing && !stop.stop_requested())
		{
			AcquirePack(workspace, pack, localUrl, stop);
		}
	}
}
