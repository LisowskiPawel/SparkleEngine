#include "SparkleLauncher/MaintenanceOperations.h"

#include "Core/Public/Paths/FileSystemPaths.h"

#include "Maintenance/MaintenanceCleanSteps.h"
#include "Workspace/LauncherProductPaths.h"
#include "Core/Public/Diagnostics/Error.h"

namespace SparkleLauncher
{
	static bool PrepareMaintenanceRequest(MaintenanceOperationPlan& plan)
	{
		if (!HasBuildSources(plan.Request.WorkspaceRoot))
		{
			SetOperationFailure(plan.Operation, OperationProblemKind::Planning, "Source workspace operations are unavailable in a portable package.", "Use a source checkout for this operation.");
			plan.ReadinessMessages.push_back(plan.Operation.Failure->Summary);
			return false;
		}
		if (plan.Request.bCleanLevelContent)
		{
			plan.Request.RequestedCleanTargets = BuildLevelCleanPaths(Filesystem::ShowcaseDirectory(plan.Request.WorkspaceRoot), {});
		}
		return true;
	}

	MaintenanceOperationPlan PlanLauncherOperation(std::string_view operationId, const MaintenanceOperationRequest& request)
	{
		MaintenanceOperationPlan plan;
		const auto definition = FindMaintenanceOperationDefinition(operationId);
		if (definition == nullptr)
		{
			plan.Operation = MakeOperationRecord(std::string(operationId), "Unknown maintenance operation");
			SetOperationFailure(plan.Operation, OperationProblemKind::Planning, "Unknown maintenance operation id.", "Choose a registered Clean operation, then retry.");
			plan.ReadinessMessages.push_back(plan.Operation.Failure->Summary);
			return plan;
		}
		plan.Request = request;
		plan.Operation = MakeOperationRecord(definition->Id, definition->DisplayName);
		try
		{
			if (!PrepareMaintenanceRequest(plan))
			{
				return plan;
			}
			plan.Steps = BuildMaintenanceCleanSteps(plan.Request);
			plan.bCanRun = request.bDestructiveActionConfirmed;
			if (!plan.bCanRun)
			{
				plan.ReadinessMessages.push_back("Clean requires explicit confirmation.");
			}
		}
		catch (const Diagnostics::Error& error)
		{
			plan.bCanRun = false;
			SetOperationFailure(plan.Operation, OperationProblemKind::Planning, error.what(), "Refresh the catalog and clean preview, then retry.");
			plan.ReadinessMessages.push_back(plan.Operation.Failure->Summary);
		}
		return plan;
	}
}
