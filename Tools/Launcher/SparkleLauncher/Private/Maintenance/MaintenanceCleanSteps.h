#pragma once

#include "SparkleLauncher/MaintenanceOperations.h"

#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

namespace SparkleLauncher
{
	std::vector<CleanScope> ResolveRequestedCleanScopes(const MaintenanceOperationRequest& request);
	std::vector<MaintenanceCleanStep> BuildMaintenanceCleanSteps(const MaintenanceOperationPlan& plan);
}
