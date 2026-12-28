// Acquires source assets for one level without modifying authored project files.

#include "Levels/LevelAcquisition.h"

#include "Assets/Public/Workspace/UserStatePaths.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Process/ChildProcess.h"
#include "Core/Public/Strings/StringUtils.h"
#include "Levels/LevelCatalog.h"
#include "Workspace/Public/ToolOutputPaths.h"

#include <QtCore/QStandardPaths>

#include <algorithm>
#include <ranges>

static constexpr const char* kAssetSyncScript = "Tools/Launcher/SparkleLauncher/Scripts/SyncAssetPack.cmake";

bool CanSyncLevels(const std::filesystem::path& workspace)
{
	std::error_code fileError;
	return std::filesystem::is_regular_file(workspace / kAssetSyncScript, fileError);
}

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
	const auto outputSize = output.size();
	const std::string outputTail = output.substr(output.size() - std::min(outputSize, shownCharacters));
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
	const auto manifestPathText = pack.ManifestPath.generic_wstring();
	const auto cacheRootText = cacheRoot.generic_wstring();
	const auto rootPathText = pack.RootPath.generic_wstring();
	const auto requiredRelativePathText = pack.RequiredRelativePath.generic_wstring();
	const auto syncScriptText = syncScript.generic_wstring();
	process.Arguments = {
		"-DSPARKLE_LOCAL_URL=" + localUrl,
		"-DSPARKLE_PACK_MANIFEST=" + Strings::ToNarrow(manifestPathText),
		"-DSPARKLE_PACK_CACHE_ROOT=" + Strings::ToNarrow(cacheRootText),
		"-DSPARKLE_PACK_EXTRACT_ROOT=" + Strings::ToNarrow(rootPathText),
		"-DSPARKLE_PACK_REQUIRED_RELATIVE=" + Strings::ToNarrow(requiredRelativePathText),
		"-P",
		Strings::ToNarrow(syncScriptText),
	};

	RunStep(process, "Install CMake for asset pack downloads or set SPARKLE_CMAKE_EXE.", "Asset pack acquisition failed.");
}

void SyncLevel(const std::filesystem::path& workspace, const std::string& levelId, std::stop_token stop, const std::string& localUrl)
{
	const LauncherLevel level = LoadLauncherLevel(workspace, levelId);
	// Install supporting packs first. The primary scene makes a level eligible for cooking.
	for (const AssetPack& pack : level.AssetPacks | std::views::reverse)
	{
		if (pack.bMissing && !stop.stop_requested())
		{
			AcquirePack(workspace, pack, localUrl, stop);
		}
	}
}
