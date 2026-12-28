// Prepares a level for cooking: downloads the asset packs it still needs, joins them where a recipe says so, and selects it.

#include "Levels/LevelAcquisition.h"

#include "Assets/Public/Workspace/UserStatePaths.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Process/ChildProcess.h"
#include "Core/Public/Strings/StringUtils.h"
#include "ToolSupport/Public/ProjectLevelCatalog.h"
#include "ToolSupport/Public/ToolOutputPaths.h"

#include <QtCore/QStandardPaths>

#include <algorithm>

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

static void AcquirePack(const std::filesystem::path& workspace, const ProjectAssetPack& pack, std::stop_token stop)
{
	const std::filesystem::path cacheRoot = Filesystem::ResolveWorkspaceStateRoot("LauncherState", workspace) / "ContentArchives" / SparkleTools::kShowcaseName;
	const std::filesystem::path syncScript = workspace / kAssetSyncScript;
	const std::filesystem::path rootRelativeToExtraction = pack.rootPath.lexically_relative(pack.extractionPath);

	Process::ChildProcessRequest process;
	process.WorkingDirectory = workspace;
	process.ExecutablePath = FindCMakeExecutable().toStdWString();
	process.Cancellation = stop;
	process.Arguments = {
		"-DSPARKLE_PACK_ID=" + pack.id,
		"-DSPARKLE_PACK_URL=" + pack.sourceUrl,
		"-DSPARKLE_PACK_ARCHIVE_NAME=" + pack.archiveName,
		"-DSPARKLE_PACK_ARCHIVE_SHA256=" + pack.archiveSha256,
		"-DSPARKLE_PACK_SOURCE_PAGE=" + pack.sourcePageUrl,
		"-DSPARKLE_PACK_LICENSE=" + pack.license,
		"-DSPARKLE_PACK_CACHE_ROOT=" + Strings::ToNarrow(cacheRoot.generic_wstring()),
		"-DSPARKLE_PACK_EXTRACT_ROOT=" + Strings::ToNarrow(pack.extractionPath.generic_wstring()),
		"-DSPARKLE_PACK_ROOT_RELATIVE=" + Strings::ToNarrow(rootRelativeToExtraction.generic_wstring()),
		"-DSPARKLE_PACK_REQUIRED_RELATIVE=" + Strings::ToNarrow(pack.requiredRelativePath.generic_wstring()),
		"-P",
		Strings::ToNarrow(syncScript.generic_wstring()),
	};

	if (!pack.sourceFilesManifestPath.empty())
	{
		process.Arguments.insert(process.Arguments.end() - 2, "-DSPARKLE_PACK_FILES_MANIFEST=" + Strings::ToNarrow(pack.sourceFilesManifestPath.generic_wstring()));
	}

	RunStep(process, "Install CMake for asset pack downloads or set SPARKLE_CMAKE_EXE.", "Asset pack acquisition failed.");
}

static void PreparePack(const std::filesystem::path& workspace, const ProjectAssetPack& pack, std::stop_token stop)
{
	const QString python = QStandardPaths::findExecutable("python");
	Process::ChildProcessRequest process;
	process.WorkingDirectory = workspace;
	process.ExecutablePath = python.isEmpty() ? L"python.exe" : python.toStdWString();
	process.Cancellation = stop;
	process.Arguments = {"-m", pack.prepareModule};
	RunStep(process, "Install Python 3 to prepare this scene.", "Scene preparation failed.");
}

void SyncLevel(const std::filesystem::path& workspace, const std::string& levelId, std::stop_token stop)
{
	if (!std::filesystem::is_regular_file(workspace / kAssetSyncScript))
	{
		throw Diagnostics::Error("Open the matching source checkout to sync level assets.");
	}

	const std::filesystem::path showcase = SparkleTools::ShowcaseDirectory(workspace);
	const ProjectLevelCatalog catalog = LoadProjectLevelCatalog(showcase);
	const ProjectLevelCatalogEntry& level = catalog.GetLevel(levelId);
	const ProjectAssetPack* joined = catalog.FindPackToPrepare(level);
	for (const ProjectAssetPack* pack : catalog.FindPacksToAcquire(level))
	{
		AcquirePack(workspace, *pack, stop);
	}
	if (joined && !stop.stop_requested())
	{
		PreparePack(workspace, *joined, stop);
	}
	if (!stop.stop_requested())
	{
		SelectProjectLevelForCooking(showcase, levelId);
	}
}
