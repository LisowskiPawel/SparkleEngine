#include "Levels/LevelRunOperations.h"

#include "Levels/CookedContentReadiness.h"
#include "Levels/CookedLevelReadiness.h"
#include "Levels/LevelOperations.h"

#include "Core/Public/Process/ChildProcess.h"
#include "Core/Public/Strings/StringUtils.h"
#include "ProjectLevelCatalog.h"
#include "ToolOutputPaths.h"

#include <algorithm>

namespace SparkleLauncher
{
	std::string OpenLevel(const LevelLaunch& level, std::stop_token stop)
	{
		if (level.bGpuCrashDebugging && level.Capture != ExternalCaptureProvider::None)
		{
			return "Set GPU Capture to None before opening with GPU crash debugging.";
		}
		const auto outputs = level.bGpuCrashDebugging ? SparkleTools::ResolveToolOutputPaths(level.Workspace, "gpu-crash") : SparkleTools::ResolveToolOutputPaths(level.Workspace);
		const char* role = level.bEditor ? "editor" : "game";
		const char* target = level.bEditor ? "ShowcaseEditor" : "ShowcaseGame";
		const auto product = outputs.ShowcaseTargetOutputs(role, level.Profile);
		Process::ChildProcessRequest request;
		request.ExecutablePath = product.BinaryDirectory / (std::string(target) + ".exe");
		request.WorkingDirectory = SparkleTools::ShowcaseDirectory(level.Workspace);

		const auto catalog = LoadProjectLevelCatalog(request.WorkingDirectory);
		const auto scene = std::ranges::find(catalog.levels, level.LevelId, &ProjectLevelCatalogEntry::id);
		if (scene == catalog.levels.end())
		{
			return "The selected level is missing from Levels.catalog.";
		}
		const auto cooked = SparkleTools::ShowcaseCookedDirectory(outputs.ProductRoot);
		if (!HasPreparedLevelScene(cooked, *scene))
		{
			std::error_code sourceError;
			const bool bHasSourceTools = std::filesystem::is_regular_file(level.Workspace / kAssetSyncScript, sourceError);
			return bHasSourceTools ? "Run Projects/Showcase/CookContent.bat for this level, then open it again."
			                       : "Use a prepared Showcase installation or the matching source checkout to cook this level.";
		}
		const auto content = InspectCookedContentReadiness(cooked, level.GraphicsApi);
		if (!content.IsReady())
		{
			return "Cook Textures and Shaders for " + level.GraphicsApi + ", then open the level again.";
		}

		std::error_code error;
		if (!std::filesystem::is_regular_file(request.ExecutablePath, error))
		{
			return "Build " + std::string(target) + " in " + level.Profile + ", then open the level again.";
		}

		request.Environment.push_back({"SPARKLE_STARTUP_LEVEL", level.LevelId});
		request.Arguments = {"--graphics-api", level.GraphicsApi};
		if (level.Profile == "DebugEditor" || level.Profile == "DevelopmentEditor")
		{
			request.Arguments.emplace_back("--capture-provider");
			request.Arguments.emplace_back(ExternalCaptureProviderToString(level.Capture));
		}
		if (level.bGpuCrashDebugging)
		{
			request.Arguments.insert(request.Arguments.end(), {"--gpu-crash-debugging", "aftermath"});
		}
		if (!level.ShaderExport.empty())
		{
			request.Arguments.insert(request.Arguments.end(), {"--shader-export", Strings::ToNarrow(level.ShaderExport.wstring())});
		}
		request.ReadinessValue = level.LevelId;
		request.Cancellation = stop;

		const auto result = Process::RunChildProcess(request);
		if (result.bReady && result.Succeeded())
		{
			return {};
		}
		return result.FailureReason.empty() ? "The application did not report that the selected level was ready." : result.FailureReason;
	}
}
