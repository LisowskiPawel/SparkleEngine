#include "SparkleLauncher/LevelRunOperations.h"

#include "Core/Public/Diagnostics/Error.h"
#include "ProjectLevelCatalog.h"
#include "ToolOutputPaths.h"
#include "Levels/CookedContentReadiness.h"
#include "Levels/CookedLevelReadiness.h"
#include "Operations/LauncherOperationExecution.h"
#include "Workspace/LauncherStatePaths.h"
#include "Core/Public/Strings/StringUtils.h"
#include "ExternalCapture/ExternalCaptureDiscovery.h"

#include <algorithm>
#include <optional>
#include <system_error>

namespace SparkleLauncher
{
	static void ConfigureLevelRunStep(LevelRunOperationPlan& plan)
	{
		Process::ChildProcessRequest& request = plan.Step.Request;
		request.Environment.push_back({"SPARKLE_STARTUP_LEVEL", plan.Request.LevelId});
		request.LogPath = ResolveLauncherOperationLogPath(plan.Request.WorkspaceRoot, kLevelRunOperation.Id, "RunLevel.txt");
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

	static bool ResolveRunProduct(LevelRunOperationPlan& plan, const SparkleTools::ToolOutputPaths& outputs)
	{
		const BuildProfileTarget expectedTarget = plan.Request.RunMode == LevelRunMode::Editor ? BuildProfileTarget::Editor : BuildProfileTarget::Game;
		const std::optional<BuildProfile> profile = FindBuildProfile(plan.Request.ProductProfile);
		if (!profile.has_value() || profile->Target != expectedTarget)
		{
			plan.Blocker = "Profile does not match the selected " + std::string(ToString(plan.Request.RunMode)) + " run mode: " + plan.Request.ProductProfile;
			return false;
		}

		const std::string target = ShowcaseTargetName(*profile);
		const auto role = plan.Request.RunMode == LevelRunMode::Editor ? "editor" : "game";
		const auto product = outputs.ShowcaseTargetOutputs(role, profile->Name);
		plan.Step.Request.ExecutablePath = product.BinaryDirectory / (target + ".exe");
		plan.Step.Request.WorkingDirectory = SparkleTools::ShowcaseDirectory(plan.Request.WorkspaceRoot);

		plan.TargetName = target;

		return true;
	}

	static std::string FindRunBlocker(const LevelRunOperationPlan& plan, const std::filesystem::path& cookedRoot, const ProjectLevelCatalogEntry& level)
	{
		std::error_code errorCode;
		if (!std::filesystem::is_regular_file(plan.Step.Request.ExecutablePath, errorCode))
		{
			return "Selected product executable is missing; compile " + plan.TargetName + " first.";
		}
		if (!HasPreparedLevelScene(cookedRoot, level))
		{
			return "The selected level definition or its cooked scene and meshes are missing or invalid. Check the level and cook Scenes and Meshes.";
		}

		const auto cooked = InspectCookedContentReadiness(cookedRoot, plan.Request.GraphicsApi);
		if (!cooked.bTexturesReady)
		{
			return "The default cooked textures are missing or incomplete. Cook Textures, then retry.";
		}
		switch (cooked.Shaders)
		{
			case CookedShaderPublicationState::Ready:
				return {};
			case CookedShaderPublicationState::Invalid:
				return "Cooked shaders are incomplete or incompatible with " + plan.Request.GraphicsApi + ". Cook Shaders, then retry.";
			case CookedShaderPublicationState::Missing:
				return "The complete cooked shader generation is missing.";
		}
		return "Unknown cooked shader state.";
	}

	std::string_view ToString(LevelRunMode mode) noexcept
	{
		switch (mode)
		{
			case LevelRunMode::Editor:
				return "editor";
			case LevelRunMode::Game:
				return "game";
		}

		return "unknown";
	}

	LevelRunOperationPlan PlanLauncherOperation(const LevelRunOperationRequest& request)
	{
		LevelRunOperationPlan plan;
		plan.Request = request;

		if (plan.Request.LevelId.empty())
		{
			plan.Blocker = "A Showcase level ID is required.";
			return plan;
		}
		if (plan.Request.GraphicsApi != "d3d12" && plan.Request.GraphicsApi != "vulkan")
		{
			plan.Blocker = "Unknown graphics API: " + plan.Request.GraphicsApi;
			return plan;
		}

		const auto capture = InspectExternalCaptureProvider(plan.Request.CaptureProvider, plan.Request.GraphicsApi, plan.Request.ProductProfile);
		if (!capture.Available())
		{
			plan.Blocker = capture.Detail;
			return plan;
		}

		const auto outputs = plan.Request.bEnableGpuCrashDebugging ? SparkleTools::ResolveToolOutputPaths(plan.Request.WorkspaceRoot, "gpu-crash")
		                                                           : SparkleTools::ResolveToolOutputPaths(plan.Request.WorkspaceRoot);
		if (!ResolveRunProduct(plan, outputs))
		{
			return plan;
		}
		try
		{
			const auto catalog = LoadProjectLevelCatalog(plan.Step.Request.WorkingDirectory);
			const auto level = std::ranges::find(catalog.levels, plan.Request.LevelId, &ProjectLevelCatalogEntry::id);
			if (level == catalog.levels.end())
			{
				throw Diagnostics::Error("Requested level '" + plan.Request.LevelId + "' is not present in Levels.catalog.");
			}
			const auto cookedRoot = SparkleTools::ShowcaseCookedDirectory(outputs.ProductRoot);
			plan.Blocker = FindRunBlocker(plan, cookedRoot, *level);
		}
		catch (const Diagnostics::Error& error)
		{
			plan.Blocker = error.what();
		}

		if (plan.Blocker.empty())
		{
			ConfigureLevelRunStep(plan);
		}

		return plan;
	}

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
