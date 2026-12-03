#include "SparkleLauncher/MaintenanceOperations.h"

#include "Maintenance/MaintenanceCleanSteps.h"
#include "Workspace/LauncherProductPaths.h"
#include "Core/Public/Diagnostics/Error.h"

#include <algorithm>

namespace SparkleLauncher
{
	static bool PrepareMaintenanceRequest(MaintenanceOperationPlan& plan, std::span<const CleanScope> scopes)
	{
		if (!HasBuildSources(plan.Request.WorkspaceRoot))
		{
			SetOperationFailure(plan.Operation, OperationProblemKind::Planning, "Source workspace operations are unavailable in a portable package.", "Use a source checkout for this operation.");
			plan.ReadinessMessages.push_back(plan.Operation.Failure->Summary);
			return false;
		}
		const bool bScopeRequiresContent = std::any_of(scopes.begin(), scopes.end(), CleanScopeRequiresContent);
		const bool bNeedsProjectScope = plan.Request.RequestedCleanTargets.empty() && bScopeRequiresContent;
		const bool bRequiresContent = plan.Request.bCleanLevelContent || bNeedsProjectScope;
		const auto projectRoot = ResolveProjectRoot(plan.Request.WorkspaceRoot, plan.Request.ContentId);
		if ((bRequiresContent || !plan.Request.ContentId.empty()) && projectRoot.empty())
		{
			SetOperationFailure(
			    plan.Operation,
			    OperationProblemKind::Prerequisite,
			    "The selected clean scope requires a content project.",
			    "Select a content project or remove project-owned outputs from the clean request, then retry.");

			plan.ReadinessMessages.push_back(plan.Operation.Failure->Summary);
			return false;
		}
		if (plan.Request.bCleanLevelContent)
		{
			plan.Request.RequestedCleanTargets = BuildLevelCleanPaths(projectRoot, {});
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
			const auto& scopes = request.RequestedCleanScopes;
			if (!PrepareMaintenanceRequest(plan, scopes))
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
