#pragma once

#include "SparkleLauncher/OperationModel.h"
#include "SparkleLauncher/LauncherProcess.h"

#include <filesystem>
#include <string>
#include <vector>

namespace SparkleLauncher
{
	struct LevelOperationRequest
	{
		std::filesystem::path WorkspaceRoot;
		std::string LevelId;
	};

	struct LevelOperationStep
	{
		std::string DisplayName;
		Process::ChildProcessRequest Request;
	};

	struct LevelOperationPlan
	{
		LevelOperationRequest Request;
		std::filesystem::path CMakePath;
		std::vector<LevelOperationStep> Steps;
		std::vector<std::string> LevelIds;
		std::vector<std::string> ReadinessMessages;
		bool bCanRun = false;
	};

	LevelOperationPlan PlanLauncherOperation(const LevelOperationRequest& request);
	OperationRecord RunLauncherOperationPlan(const LevelOperationPlan& plan, OperationRecord operation, const Process::ChildProcessOutputCallback& outputCallback, std::stop_token cancellation);
}
