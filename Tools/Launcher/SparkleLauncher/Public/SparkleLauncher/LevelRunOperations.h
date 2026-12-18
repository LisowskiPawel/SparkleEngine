#pragma once

#include "RHI/Public/Diagnostics/ExternalCaptureProvider.h"

#include "SparkleLauncher/BuildProfileCatalog.h"
#include "SparkleLauncher/OperationModel.h"
#include "SparkleLauncher/LauncherProcess.h"

#include <cstdint>
#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

namespace SparkleLauncher
{
	enum class LevelRunMode : std::uint8_t
	{
		Editor,
		Game
	};

	struct LevelRunOperationRequest
	{
		std::filesystem::path WorkspaceRoot;
		LevelRunMode RunMode = LevelRunMode::Editor;
		std::string ProductProfile = "DevelopmentEditor";
		std::string LevelId;
		std::string GraphicsApi = "d3d12";
		ExternalCaptureProvider CaptureProvider = ExternalCaptureProvider::None;
		bool bEnableGpuCrashDebugging = false;
		std::filesystem::path ShaderExportPath;
	};

	struct LevelRunOperationStep
	{
		std::string DisplayName;
		Process::ChildProcessRequest Request;
	};

	struct LevelRunOperationPlan
	{
		LevelRunOperationRequest Request;
		std::string TargetName;
		LevelRunOperationStep Step;
		std::vector<std::string> ReadinessMessages;
		bool bCanRun = false;
	};

	std::string_view ToString(LevelRunMode mode) noexcept;
	LevelRunOperationPlan PlanLauncherOperation(const LevelRunOperationRequest& request);
	OperationRecord RunLauncherOperationPlan(const LevelRunOperationPlan& plan, OperationRecord operation, const Process::ChildProcessOutputCallback& outputCallback, std::stop_token cancellation);
}
