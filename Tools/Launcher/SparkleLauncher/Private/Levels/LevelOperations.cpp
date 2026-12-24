#include "Levels/LevelOperations.h"

#include "Assets/Public/Workspace/ProductUserStatePaths.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Paths/PathUtils.h"
#include "Core/Public/Process/ChildProcess.h"
#include "Core/Public/Strings/StringUtils.h"
#include "ProjectLevelCatalog.h"
#include "ToolOutputPaths.h"

#include <QtCore/QStandardPaths>

#include <algorithm>

namespace SparkleLauncher
{
	LevelAcquisition PlanLevelAcquisition(const ProjectLevelCatalog& catalog, const ProjectLevelCatalogEntry& level)
	{
		std::error_code error;
		if (!std::filesystem::is_regular_file(level.sourcePath, error))
		{
			return {.Blocker = "Level definition is missing: " + level.sourcePath.string()};
		}

		LevelAcquisition result;
		const auto pack = catalog.assetPacks.find(level.assetPackId);
		if (pack != catalog.assetPacks.end() && pack->second.FindMissingInput())
		{
			result.Pack = &pack->second;
		}
		const auto& source = level.sceneSourcePath;
		const bool bSourceMissing = !source.empty() && !std::filesystem::is_regular_file(source, error);
		const bool bPackSuppliesSource = result.Pack && Paths::IsUnderRoot(source, result.Pack->extractionPath);
		if (bSourceMissing && !bPackSuppliesSource)
		{
			return {.Blocker = "Scene source is missing: " + source.string()};
		}
		return result;
	}

	static void AcquirePack(const std::filesystem::path& workspace, const std::filesystem::path& showcase, const ProjectAssetPack& pack, std::stop_token stop)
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

		const auto cacheRoot = Filesystem::ResolveLauncherStateRoot(workspace) / "ContentArchives" / SparkleTools::kShowcaseName;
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
			return;
		}
		if (result.bExecutableNotFound)
		{
			throw Diagnostics::Error("Install CMake for asset pack downloads or set SPARKLE_CMAKE_EXE.");
		}
		constexpr std::size_t shownCharacters = 2000;
		const auto& output = result.CapturedOutput;
		throw Diagnostics::Error(output.empty() ? "Asset pack acquisition failed. " + result.FailureReason : output.substr(output.size() - std::min(output.size(), shownCharacters)));
	}

	void SyncLevel(const std::filesystem::path& workspace, const std::string& levelId, std::stop_token stop)
	{
		if (!std::filesystem::is_regular_file(workspace / kAssetSyncScript))
		{
			throw Diagnostics::Error("Open the matching source checkout to sync level assets.");
		}

		const auto showcase = SparkleTools::ShowcaseDirectory(workspace);
		const auto catalog = LoadProjectLevelCatalog(showcase);
		const auto acquisition = PlanLevelAcquisition(catalog, catalog.GetLevel(levelId));
		if (!acquisition.Blocker.empty())
		{
			throw Diagnostics::Error(acquisition.Blocker);
		}
		if (acquisition.Pack)
		{
			AcquirePack(workspace, showcase, *acquisition.Pack, stop);
		}
		if (!stop.stop_requested())
		{
			SelectProjectLevelForCooking(showcase, levelId);
		}
	}
}
