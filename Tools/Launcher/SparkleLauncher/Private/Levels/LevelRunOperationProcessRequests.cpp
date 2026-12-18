#include "Levels/LevelRunOperationProcessRequests.h"

#include "Workspace/LauncherStatePaths.h"
#include "Core/Public/Strings/StringUtils.h"

namespace SparkleLauncher
{
	void ConfigureLevelRunStep(LevelRunOperationPlan& plan)
	{
		Process::ChildProcessRequest& request = plan.Step.Request;
		request.Environment.push_back({"SPARKLE_STARTUP_LEVEL", plan.Request.LevelId});
		request.LogPath = ResolveLauncherOperationLogPath(plan.Request.WorkspaceRoot, plan.Operation.Id, "RunLevel.txt");
		request.Arguments = {"--graphics-api", plan.Request.GraphicsApi};

		if (plan.Request.ProductProfile == "DebugEditor" || plan.Request.ProductProfile == "DevelopmentEditor")
		{
			request.Arguments.emplace_back("--capture-provider");
			request.Arguments.emplace_back(ExternalCaptureProviderToString(plan.Request.CaptureProvider));
		}

		if (plan.Request.bEnableGpuCrashDebugging)
		{
			request.Arguments.insert(request.Arguments.end(), {"--gpu-crash-debugging", "aftermath"});
		}
		if (!plan.Request.ShaderExportPath.empty())
		{
			request.Arguments.insert(request.Arguments.end(), {"--shader-export", Strings::ToNarrow(plan.Request.ShaderExportPath.wstring())});
		}
		request.ReadinessValue = plan.Request.LevelId;

		plan.Step.DisplayName = (plan.Request.RunMode == LevelRunMode::Editor ? "Open " : "Run ") + plan.Request.LevelId;
	}
}
