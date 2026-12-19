#include "Levels/LevelRunOperations.h"

#include "Levels/CookedContentReadiness.h"
#include "Levels/CookedLevelReadiness.h"
#include "Levels/LevelOperations.h"

#include "Core/Public/Process/ChildProcess.h"
#include "ProjectLevelCatalog.h"

#include <algorithm>

namespace SparkleLauncher
{
	SparkleTools::ToolOutputPaths ResolveLevelOutputs(const std::filesystem::path& workspace, bool bGpuCrashDebugging)
	{
		return bGpuCrashDebugging ? SparkleTools::ResolveToolOutputPaths(workspace, "gpu-crash") : SparkleTools::ResolveToolOutputPaths(workspace);
	}

	static Process::ChildProcessRequest BuildLevelLaunchRequest(const LevelLaunch& level, const SparkleTools::ToolOutputPaths& outputs, const char* target, std::stop_token stop)
	{
		const char* role = level.bEditor ? "editor" : "game";
		const auto product = outputs.ShowcaseTargetOutputs(role, level.Profile);
		Process::ChildProcessRequest request;
		request.ExecutablePath = product.BinaryDirectory / (std::string(target) + ".exe");
		request.WorkingDirectory = SparkleTools::ShowcaseDirectory(level.Workspace);
		request.Environment.push_back({"SPARKLE_STARTUP_LEVEL", level.LevelId});
		request.Arguments = {"--graphics-api", level.GraphicsApi};
		const bool bSupportsCapture = level.Profile == "DebugEditor" || level.Profile == "DevelopmentEditor";
		if (bSupportsCapture)
		{
			request.Arguments.emplace_back("--capture-provider");
			request.Arguments.emplace_back(ExternalCaptureProviderToString(level.Capture));
		}
		if (level.bGpuCrashDebugging)
		{
			request.Arguments.emplace_back("-gpucrashdebugging");
		}
		request.ReadinessValue = level.LevelId;
		request.Cancellation = stop;
		return request;
	}

	static std::string CheckLevelContent(const LevelLaunch& level, const std::filesystem::path& project, const std::filesystem::path& productRoot)
	{
		const auto catalog = LoadProjectLevelCatalog(project);
		const auto scene = std::ranges::find(catalog.levels, level.LevelId, &ProjectLevelCatalogEntry::id);
		if (scene == catalog.levels.end())
		{
			return "The selected level is missing from Levels.catalog.";
		}
		const auto cooked = SparkleTools::ShowcaseCookedDirectory(productRoot);
		const auto cookCommand = level.bGpuCrashDebugging ? "Projects/Showcase/CookContent.bat DevelopmentEditor gpu-crash" : "Projects/Showcase/CookContent.bat";
		if (!HasPreparedLevelScene(cooked, *scene))
		{
			std::error_code sourceError;
			const bool bHasSourceTools = std::filesystem::is_regular_file(level.Workspace / kAssetSyncScript, sourceError);
			return bHasSourceTools ? "Run " + std::string(cookCommand) + " for this level, then open it again."
			                       : "Use a prepared Showcase installation or the matching source checkout to cook this level.";
		}
		if (!HasPreparedSharedContent(cooked, level.GraphicsApi))
		{
			return "Run " + std::string(cookCommand) + " to prepare textures and " + level.GraphicsApi + " shaders.";
		}
		return {};
	}

	static std::string CheckLevelExecutable(const LevelLaunch& level, const std::filesystem::path& executable, const char* target)
	{
		std::error_code error;
		if (!std::filesystem::is_regular_file(executable, error))
		{
			const auto build = level.bGpuCrashDebugging ? " in the gpu-crash variant, then open the level again." : ", then open the level again.";
			return "Build " + std::string(target) + " in " + level.Profile + build;
		}
		return {};
	}

	std::string OpenLevel(const LevelLaunch& level, std::stop_token stop)
	{
		if (level.bGpuCrashDebugging && level.Capture != ExternalCaptureProvider::None)
		{
			return "Set GPU Capture to None before opening with GPU crash debugging.";
		}
		const auto outputs = ResolveLevelOutputs(level.Workspace, level.bGpuCrashDebugging);
		const char* target = level.bEditor ? "ShowcaseEditor" : "ShowcaseGame";
		const auto request = BuildLevelLaunchRequest(level, outputs, target, stop);
		if (auto failure = CheckLevelContent(level, request.WorkingDirectory, outputs.ProductRoot); !failure.empty())
		{
			return failure;
		}
		if (auto failure = CheckLevelExecutable(level, request.ExecutablePath, target); !failure.empty())
		{
			return failure;
		}

		const auto result = Process::RunChildProcess(request);
		if (result.bReady && result.Succeeded())
		{
			return {};
		}
		return result.FailureReason.empty() ? "The application did not report that the selected level was ready." : result.FailureReason;
	}
}
