#include "SparkleLauncher/CookOperations.h"

#include "Cook/CookStepExecution.h"

#include <optional>

namespace SparkleLauncher
{
	OperationRecord RunLauncherOperationPlan(CookOperationPlan plan, const Process::ChildProcessOutputCallback& outputCallback, std::stop_token cancellation)
	{
		OperationRecord operation = plan.Operation;
		MarkOperationStarted(operation, operation.LogPath);

		if (!plan.bCanRun)
		{
			SetOperationFailure(
			    operation,
			    OperationProblemKind::Prerequisite,
			    plan.ReadinessMessages.empty() ? "Cook operation is not ready to run." : plan.ReadinessMessages.front(),
			    "Build the required cooking tools or acquire the missing source content named above, then retry this cook operation.");

			MarkOperationFinished(operation, OperationStatus::Failed, std::nullopt);
			return operation;
		}

		for (const auto& step : plan.Steps)
		{
			if (cancellation.stop_requested())
			{
				FinishCanceledCookStep(operation, step.DisplayName + " was canceled.");
				return operation;
			}
			if (!ExecuteCookStep(step, plan.Request.bShaderEnableDebugInfo, operation, outputCallback, cancellation))
			{
				return operation;
			}
		}

		MarkOperationFinished(operation, OperationStatus::Succeeded, 0);
		return operation;
	}
}
