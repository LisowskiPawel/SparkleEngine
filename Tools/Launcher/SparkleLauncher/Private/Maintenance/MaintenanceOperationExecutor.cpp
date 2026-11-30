#include "SparkleLauncher/MaintenanceOperations.h"

#include "Core/Public/Diagnostics/Logger.h"
#include "Core/Public/Paths/PathUtils.h"
#include "Dependencies/SourceDependencyCacheAccess.h"
#include "Maintenance/MaintenanceCleanExecution.h"
#include "Maintenance/MaintenanceCleanSteps.h"
#include "Levels/LevelSelectionCommit.h"
#include "Operations/LauncherOperationProgress.h"
#include "ToolOutputPaths.h"
#include "Workspace/LauncherProductPaths.h"

#include <algorithm>
#include <optional>
#include <utility>

namespace SparkleLauncher
{

	static std::string MakeCleanFailureSummary(const MaintenanceCleanStep& step, const std::string& errorMessage)
	{
		std::string summary = errorMessage.empty() ? "Clean blocked by locked files or permissions." : errorMessage;
		summary += " Scope: " + step.DestructivePath.string();
		return summary;
	}

	static void FinishCanceledClean(OperationRecord& operation, std::size_t completed)
	{
		SetOperationFailure(
		    operation,
		    OperationProblemKind::Cancellation,
		    "Clean was canceled after " + std::to_string(completed) + " completed step(s). Removed files stay removed.",
		    "Review the remaining generated outputs before retrying Clean.");
		MarkOperationFinished(operation, OperationStatus::Canceled);
	}

	static bool CleanTouchesSourceCache(const MaintenanceOperationPlan& plan)
	{
		const auto outputs = SparkleTools::ResolveToolOutputPaths(plan.Request.WorkspaceRoot);
		const auto& cacheRoot = outputs.DependencyCacheRoot;
		return std::ranges::any_of(
		    plan.Steps,
		    [&cacheRoot](const MaintenanceCleanStep& step)
		    {
			    const bool bContainsCache = Paths::IsUnderRoot(cacheRoot, step.DestructivePath);
			    const bool bInsideCache = Paths::IsUnderRoot(step.DestructivePath, cacheRoot);
			    return bContainsCache || bInsideCache;
		    });
	}

	static bool RunCleanSteps(MaintenanceOperationPlan& plan, const Process::ChildProcessOutputCallback& outputCallback, std::stop_token cancellation, OperationRecord& operation)
	{
		const auto& steps = plan.Steps;
		auto& preservedPaths = plan.Request.PreservedPaths;
		if (const auto activeLogFilePath = Logging::GetActiveLogFilePath())
		{
			preservedPaths.push_back(*activeLogFilePath);
		}

		for (std::size_t stepIndex = 0; stepIndex < steps.size(); ++stepIndex)
		{
			const auto& step = steps[stepIndex];
			ReportOperationProgress(outputCallback, step.DisplayName, stepIndex, steps.size());
			if (cancellation.stop_requested())
			{
				FinishCanceledClean(operation, stepIndex);
				return false;
			}
			std::string errorMessage;
			if (!RunCleanStep(step, preservedPaths, errorMessage))
			{
				SetOperationFailure(
				    operation,
				    OperationProblemKind::Filesystem,
				    MakeCleanFailureSummary(step, errorMessage),
				    "Close processes using this scope, verify path permissions, then retry Clean.");
				MarkOperationFinished(operation, OperationStatus::Failed);
				return false;
			}
			ReportOperationProgress(outputCallback, step.DisplayName, stepIndex + 1, steps.size());
		}
		if (cancellation.stop_requested())
		{
			FinishCanceledClean(operation, steps.size());
			return false;
		}
		return true;
	}

	OperationRecord RunLauncherOperationPlan(MaintenanceOperationPlan plan, const Process::ChildProcessOutputCallback& outputCallback, std::stop_token cancellation)
	{
		OperationRecord operation = std::move(plan.Operation);
		MarkOperationStarted(operation, operation.LogPath);

		if (!plan.bCanRun)
		{
			SetOperationFailure(
			    operation,
			    OperationProblemKind::Prerequisite,
			    plan.ReadinessMessages.empty() ? "Clean operation is not ready to run." : plan.ReadinessMessages.front(),
			    "Adjust the selected clean scope or resolve the reported path prerequisite, then retry.");

			MarkOperationFinished(operation, OperationStatus::Failed);
			return operation;
		}
		if (cancellation.stop_requested())
		{
			FinishCanceledClean(operation, 0);
			return operation;
		}
		std::optional<SourceDependencyCacheAccess> cacheAccess;
		if (CleanTouchesSourceCache(plan))
		{
			cacheAccess.emplace(plan.Request.WorkspaceRoot, SourceDependencyCacheAccessMode::Write);
			if (!cacheAccess->IsAcquired())
			{
				SetOperationFailure(operation, OperationProblemKind::Filesystem, cacheAccess->GetErrorMessage(), "Wait for source-cache readers or writers to settle, then retry Clean.");
				MarkOperationFinished(operation, OperationStatus::Failed);
				return operation;
			}
		}
		if (!RunCleanSteps(plan, outputCallback, cancellation, operation))
		{
			return operation;
		}
		if (plan.Request.bCleanLevelContent)
		{
			const auto projectRoot = ResolveProjectRoot(plan.Request.WorkspaceRoot, plan.Request.ContentId);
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
