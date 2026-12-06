#include "SparkleLauncher/LevelOperations.h"

#include "Core/Public/Paths/FileSystemPaths.h"

#include "Levels/LevelOperationProcessRequests.h"
#include "Levels/AssetPackSyncPlanner.h"
#include "ProjectLevelCatalog.h"

#include "Core/Public/Diagnostics/Error.h"
#include "SparkleLauncher/ToolResolver.h"

#include <algorithm>
#include <set>
#include <utility>

namespace SparkleLauncher
{
	const std::vector<LevelOperationDefinition>& GetLevelOperationDefinitions()
	{
		static const std::vector<LevelOperationDefinition> definitions = {
		    {"levels.sync", "Sync Levels", "Select levels and acquire their asset packs without changing code, workspace, or SDK dependencies."},
		};

		return definitions;
	}

	const LevelOperationDefinition* FindLevelOperationDefinition(std::string_view operationId)
	{
		const std::vector<LevelOperationDefinition>& definitions = GetLevelOperationDefinitions();
		const auto found = std::find_if(definitions.begin(), definitions.end(), [operationId](const LevelOperationDefinition& definition) { return definition.Id == operationId; });
		return found == definitions.end() ? nullptr : &*found;
	}

	static void PlanLevelSync(LevelOperationPlan& plan)
	{
		const auto root = Filesystem::ShowcaseDirectory(plan.Request.WorkspaceRoot);
		const auto catalog = LoadProjectLevelCatalog(root);
		const auto requestedIds = std::exchange(plan.Request.RequestedLevelIds, {});
		std::set<const ProjectAssetPack*> scheduled;
		const auto planLevel = [&](const ProjectLevelCatalogEntry& level)
		{
			auto acquisition = PlanLevelAcquisition(catalog, level);
			if (!acquisition.Blocker.empty())
			{
				if (!plan.Request.bSelectAvailableLevels)
				{
					throw Diagnostics::Error(acquisition.Blocker);
				}
				plan.ReadinessMessages.push_back(std::move(acquisition.Blocker));
				return;
			}
			plan.Request.RequestedLevelIds.push_back(level.id);
			if (const auto* pack = acquisition.Pack; pack != nullptr && scheduled.insert(pack).second)
			{
				plan.Steps.push_back(MakeAssetPackSyncStep(plan, *pack));
			}
		};

		if (plan.Request.bSelectAvailableLevels || requestedIds.empty())
		{
			for (const auto& level : catalog.levels)
			{
				const bool bInclude = plan.Request.bSelectAvailableLevels ? level.id != "Empty" : level.bSelected;
				if (bInclude)
				{
					planLevel(level);
				}
			}
		}
		else
		{
			for (const auto& id : requestedIds)
			{
				const auto level = std::ranges::find(catalog.levels, id, &ProjectLevelCatalogEntry::id);
				if (level == catalog.levels.end())
				{
					throw Diagnostics::Error("Requested level '" + id + "' is not present in the level catalog.");
				}
				planLevel(*level);
			}
		}
		if (plan.Request.bSelectAvailableLevels && plan.Request.RequestedLevelIds.empty() && plan.ReadinessMessages.empty())
		{
			throw Diagnostics::Error("No levels have a supported synchronization path.");
		}
	}

	static bool InspectLevelSyncTools(LevelOperationPlan& plan)
	{
		std::error_code error;
		const bool bScriptPresent = std::filesystem::is_regular_file(plan.Request.WorkspaceRoot / "Tools/Launcher/SparkleLauncher/Scripts/SyncAssetPack.cmake", error);
		if (!bScriptPresent || error)
		{
			plan.ReadinessMessages.push_back("Asset sync requires the source acquisition script. Open the matching source checkout to use this developer tool.");
			return false;
		}
		const ToolResolveResult cmake = ResolveKnownTool(KnownTool::CMake);
		if (!cmake.bFound)
		{
			plan.ReadinessMessages.push_back(cmake.FailureReason);
			return false;
		}
		plan.CMakePath = cmake.Path;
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
		if (!InspectLevelSyncTools(plan))
		{
			return plan;
		}
		try
		{
			PlanLevelSync(plan);
			plan.bCanRun = !plan.Request.bSelectAvailableLevels || !plan.Request.RequestedLevelIds.empty();
		}
		catch (const Diagnostics::Error& error)
		{
			plan.ReadinessMessages.push_back(error.what());
		}
		return plan;
	}
}
