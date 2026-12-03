#pragma once

#include <filesystem>
#include <string>

namespace SparkleLauncher
{
	struct MaintenanceCleanStep;
	bool RunCleanStep(const MaintenanceCleanStep& step, const std::filesystem::path& workspaceRoot, std::string& outErrorMessage);
}
