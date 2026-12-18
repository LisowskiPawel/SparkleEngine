#include "SparkleLauncher/LevelOperations.h"

#include "Operations/LauncherOperationExecution.h"
#include "Workspace/LauncherStatePaths.h"
#include "Core/Public/Strings/StringUtils.h"
#include "Levels/AssetPackSyncPlanner.h"
#include "Levels/LevelSelectionWriter.h"
#include "ProjectLevelCatalog.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Environment/EnvironmentVariables.h"
#include "ToolOutputPaths.h"

#include <set>
#include <sstream>
#include <system_error>
#include <utility>

namespace SparkleLauncher
{
	static LevelOperationStep MakeAssetPackSyncStep(const LevelOperationPlan& plan, const ProjectAssetPack& pack)
	{
		const std::filesystem::path projectRoot = SparkleTools::ShowcaseDirectory(plan.Request.WorkspaceRoot);
		const LauncherStatePaths statePaths = ResolveLauncherStatePaths(plan.Request.WorkspaceRoot);
		const std::filesystem::path cacheRoot = statePaths.ContentArchivesRoot / SparkleTools::kShowcaseName;
		const std::filesystem::path rootRelativeToExtraction = pack.rootPath.lexically_relative(pack.extractionPath);

		const std::filesystem::path syncScript = plan.Request.WorkspaceRoot / "Tools/Launcher/SparkleLauncher/Scripts/SyncAssetPack.cmake";

		Process::ChildProcessRequest process;
		process.WorkingDirectory = plan.Request.WorkspaceRoot;
		process.LogPath = ResolveLauncherOperationLogPath(plan.Request.WorkspaceRoot, kLevelSyncOperation.Id, "AssetPack-" + pack.id + ".txt");
		process.ExecutablePath = plan.CMakePath;

		process.Arguments = {
		    "-DSPARKLE_PACK_ID=" + pack.id,
		    "-DSPARKLE_PACK_URL=" + pack.sourceUrl,
		    "-DSPARKLE_PACK_ARCHIVE_NAME=" + pack.archiveName,
		    "-DSPARKLE_PACK_ARCHIVE_BYTES=" + std::to_string(pack.archiveBytes),
		    "-DSPARKLE_PACK_ARCHIVE_SHA256=" + pack.archiveSha256,
		    "-DSPARKLE_PACK_SOURCE_PAGE=" + pack.sourcePageUrl,
		    "-DSPARKLE_PACK_LICENSE=" + pack.license,
		    "-DSPARKLE_PACK_PROJECT_ROOT=" + Strings::ToNarrow(projectRoot.generic_wstring()),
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
		return {.DisplayName = "Acquire " + pack.displayName, .Request = std::move(process)};
	}

	static std::filesystem::path FindCMakeExecutable()
	{
		std::string searchPath;
		Environment::TryGetVariable("PATH", searchPath);
		std::istringstream paths(searchPath);
		std::error_code error;
		for (std::string directory; std::getline(paths, directory, ';');)
		{
			if (directory.empty())
			{
				continue;
			}
			const auto candidate = std::filesystem::path(directory) / "cmake.exe";
			if (std::filesystem::is_regular_file(candidate, error))
			{
				return candidate;
			}
		}

		std::string overridePath;
		if (Environment::TryGetVariable("SPARKLE_CMAKE_EXE", overridePath) && std::filesystem::is_regular_file(overridePath, error))
		{
			return overridePath;
		}

		std::string programFiles;
		if (Environment::TryGetVariable("ProgramFiles", programFiles))
		{
			const auto installed = std::filesystem::path(programFiles) / "CMake/bin/cmake.exe";
			if (std::filesystem::is_regular_file(installed, error))
			{
				return installed;
			}
		}
		return {};
	}

	static void PlanLevelSync(LevelOperationPlan& plan)
	{
		const auto root = SparkleTools::ShowcaseDirectory(plan.Request.WorkspaceRoot);
		const auto catalog = LoadProjectLevelCatalog(root);
		std::set<const ProjectAssetPack*> scheduled;
		for (const auto& level : catalog.levels)
		{
			const bool bInclude = plan.Request.LevelId.empty() ? level.bSelected : level.id == plan.Request.LevelId;
			if (!bInclude)
			{
				continue;
			}

			const auto acquisition = PlanLevelAcquisition(catalog, level);
			if (!acquisition.Blocker.empty())
			{
				throw Diagnostics::Error(acquisition.Blocker);
			}
			plan.LevelIds.push_back(level.id);
			if (const auto* pack = acquisition.Pack; pack != nullptr && scheduled.insert(pack).second)
			{
				if (plan.CMakePath.empty())
				{
					plan.CMakePath = FindCMakeExecutable();
					if (plan.CMakePath.empty())
					{
						throw Diagnostics::Error("Install CMake for asset pack downloads, add it to PATH or set SPARKLE_CMAKE_EXE.");
					}
				}
				plan.Steps.push_back(MakeAssetPackSyncStep(plan, *pack));
			}
		}

		if (!plan.Request.LevelId.empty() && plan.LevelIds.empty())
		{
			throw Diagnostics::Error("Requested level '" + plan.Request.LevelId + "' is not present in Levels.catalog.");
		}
	}

	LevelOperationPlan PlanLauncherOperation(const LevelOperationRequest& request)
	{
		LevelOperationPlan plan;
		plan.Request = request;
		std::error_code errorCode;
		const bool bScriptPresent = std::filesystem::is_regular_file(request.WorkspaceRoot / "Tools/Launcher/SparkleLauncher/Scripts/SyncAssetPack.cmake", errorCode);
		if (!bScriptPresent)
		{
			plan.Blocker = "Asset sync requires the source acquisition script. Open the matching source checkout to use this developer tool.";
			return plan;
		}
		try
		{
			PlanLevelSync(plan);
		}
		catch (const Diagnostics::Error& error)
		{
			plan.Blocker = error.what();
		}
		return plan;
	}

	static bool AcquireLevelPacks(const std::vector<LevelOperationStep>& steps, const Process::ChildProcessOutputCallback& outputCallback, OperationRecord& operation, std::stop_token cancellation)
	{
		for (const auto& step : steps)
		{
			Process::ChildProcessRequest request = step.Request;
			request.Cancellation = cancellation;
			AppendProcessOutputCallback(request, outputCallback);
			operation.LogPath = request.LogPath;

			const Process::ChildProcessResult result = Process::RunChildProcess(request);
			if (!result.Succeeded())
			{
				if (result.bCancelled)
				{
					const auto summary = result.FailureReason.empty() ? step.DisplayName + " was canceled." : result.FailureReason;
					SetOperationFailure(operation, OperationProblemKind::Cancellation, summary, "Run Sync again when ready.");
				}
				else
				{
					const std::string summary = result.FailureReason.empty() ? "Asset pack acquisition failed." : result.FailureReason;
					SetProcessOperationFailure(operation, result.StartFailure, summary, "Correct the first asset acquisition error in the named log, then retry Sync.");
				}
				MarkOperationFinished(operation, result.bCancelled ? OperationStatus::Canceled : OperationStatus::Failed, result.ExitCode);
				return false;
			}
		}

		return true;
	}

	static bool VerifyAcquiredSources(const std::filesystem::path& root, const std::vector<std::string>& levelIds, OperationRecord& operation)
	{
		try
		{
			const auto catalog = LoadProjectLevelCatalog(root);
			RequireLevelSourceInputs(catalog, levelIds);
			return true;
		}
		catch (const Diagnostics::Error& error)
		{
			SetOperationFailure(operation, OperationProblemKind::Prerequisite, error.what(), "Restore the reported input, then retry Sync.");
			MarkOperationFinished(operation, OperationStatus::Failed, std::nullopt);
			return false;
		}
	}

	OperationRecord RunLauncherOperationPlan(const LevelOperationPlan& plan, OperationRecord operation, const Process::ChildProcessOutputCallback& outputCallback, std::stop_token cancellation)
	{
		if (!AcquireLevelPacks(plan.Steps, outputCallback, operation, cancellation))
		{
			return operation;
		}

		const auto root = SparkleTools::ShowcaseDirectory(plan.Request.WorkspaceRoot);
		if (cancellation.stop_requested())
		{
			SetOperationFailure(operation, OperationProblemKind::Cancellation, "Level sync was canceled before verification and selection.", "Run Sync again when ready.");
			MarkOperationFinished(operation, OperationStatus::Canceled);
			return operation;
		}

		if (plan.Request.LevelId.empty())
		{
			if (!VerifyAcquiredSources(root, plan.LevelIds, operation))
			{
				return operation;
			}
		}
		else
		{
			std::string error;
			if (!WriteLevelSelection(root, plan.LevelIds, error))
			{
				SetOperationFailure(operation, OperationProblemKind::Filesystem, "Level selection could not be committed: " + error, "Resolve the reported prerequisite, then retry the operation.");
				MarkOperationFinished(operation, OperationStatus::Failed);
				return operation;
			}
		}

		MarkOperationFinished(operation, OperationStatus::Succeeded, 0);
		return operation;
	}

}
