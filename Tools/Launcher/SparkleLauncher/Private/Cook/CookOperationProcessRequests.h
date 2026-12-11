#pragma once

#include "SparkleLauncher/CookOperations.h"

#include <vector>

namespace SparkleLauncher
{
	std::vector<CookOperationStep> BuildCookProcessStepsForPlan(const CookOperationPlan& plan);
}
