#pragma once

#include "RHI/Public/Diagnostics/ExternalCaptureProvider.h"
#include "ToolOutputPaths.h"

#include <filesystem>
#include <stop_token>
#include <string>

namespace SparkleLauncher
{
	struct LevelLaunch
	{
		std::filesystem::path Workspace;
		std::string LevelId;
		std::string Profile;
		std::string GraphicsApi;
		ExternalCaptureProvider Capture = ExternalCaptureProvider::None;
		bool bEditor = true;
		bool bGpuCrashDebugging = false;
	};

	SparkleTools::ToolOutputPaths ResolveLevelOutputs(const std::filesystem::path& workspace, bool bGpuCrashDebugging);
	std::string OpenLevel(const LevelLaunch& level, std::stop_token stop);
}
