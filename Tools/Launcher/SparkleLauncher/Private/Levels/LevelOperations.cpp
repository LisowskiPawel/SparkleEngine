#include "Levels/LevelOperations.h"

#include "Levels/AssetPackSyncPlanner.h"
#include "Levels/LevelSelectionWriter.h"

#include "Core/Public/Paths/WorkspaceUserStatePaths.h"
#include "Core/Public/Process/ChildProcess.h"
#include "Core/Public/Strings/StringUtils.h"
#include "ProjectLevelCatalog.h"
#include "ToolOutputPaths.h"

#include <QtCore/QStandardPaths>

#include <algorithm>

namespace SparkleLauncher
{
	static std::string AcquirePack(const std::filesystem::path& workspace, const std::filesystem::path& showcase, const ProjectAssetPack& pack, std::stop_token stop)
	{
		QString cmake = QStandardPaths::findExecutable("cmake");
		if (cmake.isEmpty())
		{
			cmake = qEnvironmentVariable("SPARKLE_CMAKE_EXE");
			if (cmake.isEmpty())
			{
				cmake = qEnvironmentVariable("ProgramFiles") + "/CMake/bin/cmake.exe";
			}
		}

		const auto state = Filesystem::ResolveWorkspaceUserStatePaths(workspace);
		const auto cacheRoot = state.LauncherRoot / "ContentArchives" / SparkleTools::kShowcaseName;
		const auto syncScript = workspace / kAssetSyncScript;
		const auto rootRelativeToExtraction = pack.rootPath.lexically_relative(pack.extractionPath);

		Process::ChildProcessRequest process;
		process.WorkingDirectory = workspace;
		process.ExecutablePath = cmake.toStdWString();
		process.Cancellation = stop;
		process.Arguments = {
		    "-DSPARKLE_PACK_ID=" + pack.id,
		    "-DSPARKLE_PACK_URL=" + pack.sourceUrl,
		    "-DSPARKLE_PACK_ARCHIVE_NAME=" + pack.archiveName,
		    "-DSPARKLE_PACK_ARCHIVE_BYTES=" + std::to_string(pack.archiveBytes),
		    "-DSPARKLE_PACK_ARCHIVE_SHA256=" + pack.archiveSha256,
		    "-DSPARKLE_PACK_SOURCE_PAGE=" + pack.sourcePageUrl,
		    "-DSPARKLE_PACK_LICENSE=" + pack.license,
		    "-DSPARKLE_PACK_PROJECT_ROOT=" + Strings::ToNarrow(showcase.generic_wstring()),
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

		const auto result = Process::RunChildProcess(process);
		if (result.Succeeded())
		{
			return {};
		}
		if (result.StartFailure == Process::ChildProcessStartFailure::ExecutableNotFound)
		{
			return "Install CMake for asset pack downloads or set SPARKLE_CMAKE_EXE.";
		}
		if (!result.CapturedOutput.empty())
		{
			return result.CapturedOutput.substr(result.CapturedOutput.size() > 2000 ? result.CapturedOutput.size() - 2000 : 0);
		}
		return result.FailureReason.empty() ? "Asset pack acquisition failed." : result.FailureReason;
	}

	std::string SyncLevel(const std::filesystem::path& workspace, const std::string& levelId, std::stop_token stop)
	{
		std::error_code errorCode;
		if (!std::filesystem::is_regular_file(workspace / kAssetSyncScript, errorCode))
		{
			return "Open the matching source checkout to sync level assets.";
		}

		const auto showcase = SparkleTools::ShowcaseDirectory(workspace);
		const auto catalog = LoadProjectLevelCatalog(showcase);
		const auto level = std::ranges::find(catalog.levels, levelId, &ProjectLevelCatalogEntry::id);
		if (level == catalog.levels.end())
		{
			return "The selected level is missing from Levels.catalog.";
		}
		const auto acquisition = PlanLevelAcquisition(catalog, *level);
		if (!acquisition.Blocker.empty())
		{
			return acquisition.Blocker;
		}
		if (acquisition.Pack != nullptr)
		{
			auto failure = AcquirePack(workspace, showcase, *acquisition.Pack, stop);
			if (!failure.empty())
			{
				return failure;
			}
		}
		if (stop.stop_requested())
		{
			return "Level sync was canceled.";
		}

		std::string error;
		if (!WriteLevelSelection(showcase, levelId, error))
		{
			return "Could not select the level for cooking. " + error;
		}
		return {};
	}
}
