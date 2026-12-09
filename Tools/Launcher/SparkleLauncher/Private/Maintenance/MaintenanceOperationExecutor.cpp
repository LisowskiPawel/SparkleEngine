#include "SparkleLauncher/MaintenanceOperations.h"

#include "Core/Public/Paths/FileSystemPaths.h"

#include "Core/Public/Paths/PathUtils.h"
#include "Dependencies/SourceDependencyCacheAccess.h"
#include "Maintenance/MaintenanceCleanExecution.h"
#include "Levels/LevelSelectionCommit.h"
#include "ToolOutputPaths.h"
#include "Workspace/LauncherProductPaths.h"

#include <algorithm>
#include <optional>
#include <utility>

namespace SparkleLauncher
{

	static void FinishCanceledClean(OperationRecord& operation, std::size_t completed)
	{
		SetOperationFailure(
		    operation,
		    OperationProblemKind::Cancellation,
		    "Clean was canceled after " + std::to_string(completed) + " completed step(s). Removed files stay removed.",
		    "Review the remaining generated outputs before retrying Clean.");
		MarkOperationFinished(operation, OperationStatus::Canceled);
	}

	static bool CleanNeedsSourceCacheLock(const MaintenanceOperationPlan& plan)
	{
		const auto outputs = SparkleTools::ResolveToolOutputPaths(plan.Request.WorkspaceRoot, "");
		return std::ranges::any_of(
		    plan.Steps,
		    [&outputs](const MaintenanceCleanStep& step)
		    { return Paths::IsUnderRoot(step.DestructivePath, outputs.BuildRoot) || Paths::IsUnderRoot(step.DestructivePath, outputs.DependencyCacheRoot); });
	}

	static bool RunCleanSteps(const MaintenanceOperationPlan& plan, std::stop_token cancellation, OperationRecord& operation)
	{
		const auto& steps = plan.Steps;
		for (std::size_t stepIndex = 0; stepIndex < steps.size(); ++stepIndex)
		{
			const auto& step = steps[stepIndex];
			if (cancellation.stop_requested())
			{
				FinishCanceledClean(operation, stepIndex);
				return false;
			}
			std::string errorMessage;
			if (!RunCleanStep(step, plan.Request.WorkspaceRoot, errorMessage))
			{
				SetOperationFailure(operation, OperationProblemKind::Filesystem, std::move(errorMessage), "Close processes using this scope, verify path permissions, then retry Clean.");
				MarkOperationFinished(operation, OperationStatus::Failed);
				return false;
			}
		}
		if (cancellation.stop_requested())
		{
			FinishCanceledClean(operation, steps.size());
			return false;
		}
		return true;
	}

	OperationRecord RunLauncherOperationPlan(MaintenanceOperationPlan plan, const Process::ChildProcessOutputCallback&, std::stop_token cancellation)
	{
		OperationRecord operation = std::move(plan.Operation);
		MarkOperationStarted(operation, operation.LogPath);

		if (!plan.bCanRun)
		{
			if (!operation.Failure)
			{
				SetOperationFailure(
				    operation,
				    OperationProblemKind::Prerequisite,
				    plan.ReadinessMessages.empty() ? "Clean operation is not ready to run." : plan.ReadinessMessages.front(),
				    "Adjust the selected clean scope or resolve the reported path prerequisite, then retry.");
			}

			MarkOperationFinished(operation, OperationStatus::Failed);
			return operation;
		}
		if (cancellation.stop_requested())
		{
			FinishCanceledClean(operation, 0);
			return operation;
		}
		std::optional<SourceDependencyCacheAccess> cacheAccess;
		if (CleanNeedsSourceCacheLock(plan))
		{
			cacheAccess.emplace(plan.Request.WorkspaceRoot, SourceDependencyCacheAccessMode::Write);
			if (!cacheAccess->IsAcquired())
			{
				SetOperationFailure(operation, OperationProblemKind::Filesystem, cacheAccess->GetErrorMessage(), "Wait for source-cache readers or writers to settle, then retry Clean.");
				MarkOperationFinished(operation, OperationStatus::Failed);
				return operation;
			}
		}
		if (!RunCleanSteps(plan, cancellation, operation))
		{
			return operation;
		}
		if (plan.Request.bCleanLevelContent)
		{
			const auto projectRoot = Filesystem::ShowcaseDirectory(plan.Request.WorkspaceRoot);
			const bool bSelectionCommitted = ClearLevelSelection(projectRoot, operation);
			if (!bSelectionCommitted)
			{
				return operation;
			}
		}

		MarkOperationFinished(operation, OperationStatus::Succeeded, 0);
		return operation;
	}
}
