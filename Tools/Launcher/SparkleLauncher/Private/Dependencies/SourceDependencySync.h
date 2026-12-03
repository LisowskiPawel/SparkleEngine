#pragma once

#include "SparkleLauncher/BuildWorkspaceOperations.h"

namespace SparkleLauncher
{
	void PrepareSourceDependencySync(BuildWorkspaceOperationPlan& plan);
	OperationRecord RunSourceDependencySync(const BuildWorkspaceOperationPlan& plan, OperationRecord operation, const Process::ChildProcessOutputCallback& output, std::stop_token cancellation);
}
