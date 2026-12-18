#include "Operations/LauncherOperationExecution.h"

#include <utility>

namespace SparkleLauncher
{
	OperationRecord DescribeLauncherOperation(const LauncherOperationInputs& inputs)
	{
		const auto& definition = std::holds_alternative<LevelRunOperationRequest>(inputs) ? kLevelRunOperation : kLevelSyncOperation;
		return {.Id = std::string(definition.Id), .DisplayName = std::string(definition.DisplayName)};
	}

	OperationRecord ExecuteLauncherOperation(const LauncherOperationInputs& inputs, std::stop_token cancellation, const Process::ChildProcessOutputCallback& outputCallback)
	{
		return std::visit(
		    [&](const auto& request)
		    {
			    OperationRecord operation = DescribeLauncherOperation(inputs);
			    const auto plan = PlanLauncherOperation(request);
			    if (plan.bCanRun)
			    {
				    return RunLauncherOperationPlan(plan, std::move(operation), outputCallback, cancellation);
			    }

			    SetOperationFailure(
			        operation,
			        OperationProblemKind::Prerequisite,
			        plan.ReadinessMessages.empty() ? "Operation readiness failed." : plan.ReadinessMessages.back(),
			        "Resolve the reported prerequisite, refresh the workflow, then retry.");
			    MarkOperationFinished(operation, OperationStatus::Skipped);
			    return operation;
		    },
		    inputs);
	}
}
