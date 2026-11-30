#pragma once

#include "SparkleLauncher/MaintenanceOperations.h"

#include <cstdint>
#include <filesystem>
#include <span>
#include <string>
#include <vector>

namespace SparkleLauncher
{
	std::vector<CleanScope> ResolveRequestedCleanScopes(const MaintenanceOperationRequest& request);
	std::vector<MaintenanceCleanStep> BuildMaintenanceCleanSteps(const MaintenanceOperationPlan& plan, std::span<const CleanScope> scopes);
}
