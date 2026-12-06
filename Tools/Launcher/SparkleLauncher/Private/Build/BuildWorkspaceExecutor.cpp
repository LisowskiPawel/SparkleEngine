#include "SparkleLauncher/BuildWorkspaceOperations.h"

#include "Build/BuildWorkspaceFailure.h"
#include "Operations/LauncherOperationProgress.h"
#include "Dependencies/SourceDependencySync.h"

#include <optional>
#include <utility>

namespace SparkleLauncher
{
	static bool RunBuildWorkspaceStep(const BuildWorkspaceOperationStep& step, const Process::ChildProcessOutputCallback& outputCallback, OperationRecord& operation, std::stop_token cancellation)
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
				SetOperationFailure(operation, OperationProblemKind::Cancellation, summary, "Run the operation again when ready.");
			}
			else
			{
				const auto summary = MakeBuildWorkspaceFailureSummary(step, result);
				const auto recoveryAction = BuildWorkspaceRecoveryAction(step);
				SetProcessOperationFailure(operation, result.StartFailure, summary, recoveryAction);
			}
			MarkOperationFinished(operation, result.bCancelled ? OperationStatus::Canceled : OperationStatus::Failed, result.ExitCode);
			return false;
		}
		return true;
	}

	OperationRecord RunLauncherOperationPlan(BuildWorkspaceOperationPlan plan, const Process::ChildProcessOutputCallback& outputCallback, std::stop_token cancellation)
	{
		OperationRecord operation = plan.Operation;
		MarkOperationStarted(operation, operation.LogPath);
		if (!plan.bCanRun)
		{
			if (!operation.Failure)
			{
				SetOperationFailure(
				    operation,
				    OperationProblemKind::Prerequisite,
				    plan.ReadinessMessages.empty() ? "Build request is incomplete." : plan.ReadinessMessages.back(),
				    "Resolve the reported prerequisite, then retry.");
			}

			MarkOperationFinished(operation, OperationStatus::Failed, std::nullopt);
			return operation;
		}

		if (plan.Kind == BuildWorkspaceOperationKind::SyncCode)
		{
			return RunSourceDependencySync(plan, std::move(operation), outputCallback, cancellation);
		}

		for (std::size_t stepIndex = 0; stepIndex < plan.Steps.size(); ++stepIndex)
		{
			const BuildWorkspaceOperationStep& step = plan.Steps[stepIndex];
			ReportOperationProgress(outputCallback, step.DisplayName, stepIndex, plan.Steps.size());
			if (!RunBuildWorkspaceStep(step, outputCallback, operation, cancellation))
			{
				return operation;
			}
			ReportOperationProgress(outputCallback, step.DisplayName, stepIndex + 1, plan.Steps.size());
		}
		MarkOperationFinished(operation, OperationStatus::Succeeded, 0);
		return operation;
	}
}
