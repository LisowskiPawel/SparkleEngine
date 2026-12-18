#pragma once

#include "SparkleLauncher/OperationModel.h"

#include <stop_token>
#include <string_view>
#include <vector>

namespace SparkleLauncher
{
	struct SourceDependencySyncRequest
	{
		std::filesystem::path WorkspaceRoot;
		std::string SourceDependencyId;
	};

	struct SourceDependencySyncPlan
	{
		OperationRecord Operation;
		std::filesystem::path WorkspaceRoot;
		std::vector<Process::ChildProcessRequest> Workers;
		std::vector<std::string> ReadinessMessages;
		bool bCanRun = false;
	};

	struct SourceDependencySyncDefinition final
	{
		std::string_view Id;
		std::string_view DisplayName;
		std::string_view Description;
	};

	inline constexpr SourceDependencySyncDefinition SourceDependencySync{"workspace.sync-code", "Sync Code", "Sync the enabled pinned source dependencies."};

	SourceDependencySyncPlan PlanLauncherOperation(std::string_view operationId, const SourceDependencySyncRequest& request);
	OperationRecord RunLauncherOperationPlan(SourceDependencySyncPlan plan, const Process::ChildProcessOutputCallback& outputCallback, std::stop_token cancellation);
}
