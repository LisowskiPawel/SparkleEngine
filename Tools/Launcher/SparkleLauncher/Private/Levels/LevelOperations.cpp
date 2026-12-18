#include "SparkleLauncher/LevelOperations.h"

#include "Levels/LevelOperationProcessRequests.h"
#include "Levels/AssetPackSyncPlanner.h"
#include "ProjectLevelCatalog.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Environment/EnvironmentVariables.h"
#include "ToolOutputPaths.h"

#include <algorithm>
#include <set>
#include <sstream>
#include <system_error>

namespace SparkleLauncher
{
	const std::vector<LevelOperationDefinition>& GetLevelOperationDefinitions()
	{
		static const std::vector<LevelOperationDefinition> definitions = {
		    {"levels.sync", "Sync Levels", "Acquire assets for a level and select it for cooking. Omit --level to sync the existing selection."},
		};

		return definitions;
	}

	const LevelOperationDefinition* FindLevelOperationDefinition(std::string_view operationId)
	{
		const std::vector<LevelOperationDefinition>& definitions = GetLevelOperationDefinitions();
		const auto found = std::find_if(definitions.begin(), definitions.end(), [operationId](const LevelOperationDefinition& definition) { return definition.Id == operationId; });
		return found == definitions.end() ? nullptr : &*found;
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

	static bool RequireLevelSyncWorkspace(LevelOperationPlan& plan)
	{
		std::error_code error;
		const bool bScriptPresent = std::filesystem::is_regular_file(plan.Request.WorkspaceRoot / "Tools/Launcher/SparkleLauncher/Scripts/SyncAssetPack.cmake", error);
		if (!bScriptPresent || error)
		{
			plan.ReadinessMessages.push_back("Asset sync requires the source acquisition script. Open the matching source checkout to use this developer tool.");
			return false;
		}
		return true;
	}

	LevelOperationPlan PlanLauncherOperation(std::string_view operationId, const LevelOperationRequest& request)
	{
		LevelOperationPlan plan;
		const auto definition = FindLevelOperationDefinition(operationId);
		if (definition == nullptr)
		{
			plan.Operation = MakeOperationRecord(std::string(operationId), "Unknown level operation");
			SetOperationFailure(plan.Operation, OperationProblemKind::Planning, "Unknown level operation id.", "Choose a registered level Sync operation, then retry.");
			plan.ReadinessMessages.push_back(plan.Operation.Failure->Summary);
			return plan;
		}
		plan.Request = request;
		plan.Operation = MakeOperationRecord(definition->Id, definition->DisplayName);
		if (!RequireLevelSyncWorkspace(plan))
		{
			return plan;
		}
		try
		{
			PlanLevelSync(plan);
			plan.bCanRun = true;
		}
		catch (const Diagnostics::Error& error)
		{
			plan.ReadinessMessages.push_back(error.what());
		}
		return plan;
	}
}
