#pragma once

#include "SparkleLauncher/MaintenanceOperations.h"

namespace SparkleLauncher
{
	std::vector<MaintenanceCleanStep> BuildMaintenanceCleanSteps(const MaintenanceOperationRequest& request);
}
