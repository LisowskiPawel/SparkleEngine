// Opens a level in the Showcase Editor or Game, and explains what is missing when it cannot.

#include "Levels/LevelLaunch.h"

#include "Levels/LevelReadiness.h"
#include "Levels/LevelAcquisition.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Process/ChildProcess.h"
#include "Levels/LevelCatalog.h"

#include <format>

SparkleTools::ToolOutputPaths ResolveLevelOutputs(const std::filesystem::path& workspace, bool bGpuCrashDebugging)
{
	const auto levelOutputs = bGpuCrashDebugging ? SparkleTools::ResolveToolOutputPaths(workspace, "gpu-crash") : SparkleTools::ResolveToolOutputPaths(workspace);
	return levelOutputs;
}

static Process::ChildProcessRequest BuildLevelLaunchRequest(const LevelLaunch& level, const SparkleTools::ToolOutputPaths& outputs, const char* target, std::stop_token stop)
{
	Process::ChildProcessRequest request;
	request.ExecutablePath = outputs.ShowcaseBinaryDirectory(level.Profile) / (std::string(target) + ".exe");
	request.WorkingDirectory = SparkleTools::ShowcaseDirectory(level.Workspace);
	request.Environment.push_back({"SPARKLE_STARTUP_LEVEL", level.LevelId});
	request.Arguments = {"--graphics-api", level.GraphicsApi};

	const bool bSupportsCapture = level.Profile == "DebugEditor" || level.Profile == "DevelopmentEditor";
	if (bSupportsCapture)
	{
		request.Arguments.emplace_back("--capture-provider");
		request.Arguments.emplace_back(DescribeExternalCaptureTool(level.Capture).Argument);
	}

	if (level.bGpuCrashDebugging)
	{
		request.Arguments.emplace_back("-gpucrashdebugging");
	}

	request.ReadinessValue = level.LevelId;
	request.Cancellation = stop;
	return request;
}

static void RequireLevelContent(const LevelLaunch& level, const SparkleTools::ToolOutputPaths& outputs)
{
	const LauncherLevel entry = LoadLauncherLevel(level.Workspace, level.LevelId);
	const std::filesystem::path cooked = SparkleTools::ShowcaseCookedDirectory(outputs.ProductRoot);

	// A build without a variant leaves its products directly in the artifact directory, which the script calls ".".
	const auto& variant = outputs.Variant;
	const std::string cookCommand = std::format("Projects/Showcase/CookContent.bat DevelopmentEditor {}", variant.empty() ? "." : variant);

	const bool bHasPreparedLevelScene = HasPreparedLevelScene(cooked, entry);
	if (!bHasPreparedLevelScene)
	{
		const bool bSourceCheckout = CanSyncLevels(level.Workspace);
		throw Diagnostics::Error(
			bSourceCheckout ? std::format("Run {} for this level, then open it again.", cookCommand) : "Use a prepared Showcase installation or the matching source checkout to cook this level.");
	}

	const bool bHasPreparedSharedContent = HasPreparedSharedContent(cooked, level.GraphicsApi);
	if (!bHasPreparedSharedContent)
	{
		const std::string message = std::format("Run {} to prepare textures and {} shaders.", cookCommand, level.GraphicsApi);
		throw Diagnostics::Error(message);
	}
}

void OpenLevel(const LevelLaunch& level, std::stop_token stop)
{
	const bool bConflictingDiagnostics = level.bGpuCrashDebugging && level.Capture != ExternalCaptureProvider::None;
	if (bConflictingDiagnostics)
	{
		throw Diagnostics::Error("Set GPU Capture to None before opening with GPU crash debugging.");
	}

	const SparkleTools::ToolOutputPaths outputs = ResolveLevelOutputs(level.Workspace, level.bGpuCrashDebugging);
	const char* target = level.Profile.ends_with("Editor") ? "ShowcaseEditor" : "ShowcaseGame";
	const Process::ChildProcessRequest request = BuildLevelLaunchRequest(level, outputs, target, stop);
	RequireLevelContent(level, outputs);

	const bool bIsRegularFile = std::filesystem::is_regular_file(request.ExecutablePath);
	if (!bIsRegularFile)
	{
		const char* variant = level.bGpuCrashDebugging ? " in the gpu-crash variant" : "";
		const std::string message = std::format("Build {} in {}{}, then open the level again.", target, level.Profile, variant);
		throw Diagnostics::Error(message);
	}

	const Process::ChildProcessResult result = Process::RunChildProcess(request);
	const bool bOperationFailed = !result.bReady || !result.Succeeded();
	if (bOperationFailed)
	{
		throw Diagnostics::Error(result.FailureReason.empty() ? "The application did not report that the selected level was ready." : result.FailureReason);
	}
}
