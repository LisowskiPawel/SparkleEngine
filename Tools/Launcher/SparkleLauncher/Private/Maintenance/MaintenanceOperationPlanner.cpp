#include "SparkleLauncher/MaintenanceOperations.h"

#include "Maintenance/MaintenanceCleanSteps.h"
#include "Workspace/LauncherProductPaths.h"
#include "Core/Public/Diagnostics/Error.h"

namespace SparkleLauncher
{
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
		plan.Operation = MakeOperationRecord(definition->Id, definition->DisplayName);
		plan.WorkspaceRoot = request.WorkspaceRoot;
		plan.bClearLevelSelection = request.bCleanLevelContent;
		if (!HasBuildSources(request.WorkspaceRoot))
		{
			SetOperationFailure(plan.Operation, OperationProblemKind::Planning, "This operation requires the workspace CMakeLists.txt.", "Use a source checkout for this operation.");
			plan.ReadinessMessages.push_back(plan.Operation.Failure->Summary);
			return plan;
		}
		try
		{
			plan.Steps = BuildMaintenanceCleanSteps(request);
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
