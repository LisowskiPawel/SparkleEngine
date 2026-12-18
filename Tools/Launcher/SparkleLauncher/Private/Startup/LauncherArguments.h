#pragma once

#include "SparkleLauncher/MaintenanceOperations.h"
#include "SparkleLauncher/LevelRunOperations.h"

#include <filesystem>
#include <iosfwd>
#include <string>

namespace SparkleLauncher
{
	struct LauncherShellArguments final
	{
		std::filesystem::path StartPath;
		std::string EditorProfile = "DevelopmentEditor";
		std::string GameProfile = "DevelopmentGame";
		std::string RunOperationId;
		std::string LevelId;
		LevelRunMode Product = LevelRunMode::Editor;
		std::string GraphicsApi = "d3d12";
		bool bEnableGpuCrashDebugging = false;
		std::filesystem::path ShaderExportPath;
		CleanScope RequestedCleanScope = CleanScope::Content;
		bool bCleanConfirmed = false;
		bool bShowHelp = false;
	};

	bool ShouldRunLauncherShell(int argc, char** argv);
	std::filesystem::path ParseLauncherGuiRoot(int argc, char** argv);

	bool ParseLauncherShellArguments(int argc, char** argv, LauncherShellArguments& outArguments, std::ostream& error);
	void PrintLauncherShellUsage(std::ostream& output);
}
