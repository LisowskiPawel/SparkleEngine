// Opens a level in the Showcase Editor or Game, and explains what is missing when it cannot.

#pragma once

#include "RHI/Public/Diagnostics/ExternalCaptureProvider.h"
#include "ToolSupport/Public/ToolOutputPaths.h"

#include <filesystem>
#include <stop_token>
#include <string>

namespace SparkleLauncher
{
	struct LevelLaunch final
	{
		std::filesystem::path Workspace;
		std::string LevelId;
		std::string Profile;
		std::string GraphicsApi;
		ExternalCaptureProvider Capture = ExternalCaptureProvider::None;
		bool bGpuCrashDebugging = false;
	};

	SparkleTools::ToolOutputPaths ResolveLevelOutputs(const std::filesystem::path& workspace, bool bGpuCrashDebugging);
	void OpenLevel(const LevelLaunch& level, std::stop_token stop);
}
