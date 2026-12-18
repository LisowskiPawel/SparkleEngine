#include "SparkleLauncher/LevelRunOperations.h"

namespace SparkleLauncher
{
	OperationRecord RunLauncherOperationPlan(const LevelRunOperationPlan& plan, OperationRecord operation, const Process::ChildProcessOutputCallback& outputCallback, std::stop_token cancellation)
	{
		const LevelRunOperationStep& step = plan.Step;
		Process::ChildProcessRequest request = step.Request;
		request.Cancellation = cancellation;
		AppendProcessOutputCallback(request, outputCallback);
		operation.LogPath = request.LogPath;

		const Process::ChildProcessResult result = Process::RunChildProcess(request);
		if (!result.bReady || !result.Succeeded())
		{
			if (result.bCancelled)
			{
				const auto summary = result.FailureReason.empty() ? step.DisplayName + " was canceled." : result.FailureReason;
				SetOperationFailure(operation, OperationProblemKind::Cancellation, summary, "Open the level again when ready.");
			}
			else
			{
				SetProcessOperationFailure(
				    operation,
				    result.StartFailure,
				    result.FailureReason.empty() ? step.DisplayName + " failed." : result.FailureReason,
				    "Review the application startup log, correct the first startup or readiness failure, then retry this level.");
			}
			MarkOperationFinished(operation, result.bCancelled ? OperationStatus::Canceled : OperationStatus::Failed, result.ExitCode);
			return operation;
		}

		MarkOperationFinished(operation, OperationStatus::Succeeded, 0);
		return operation;
	}
}
