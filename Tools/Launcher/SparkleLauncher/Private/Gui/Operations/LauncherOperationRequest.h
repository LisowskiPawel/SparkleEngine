#pragma once

#include "Operations/LauncherOperationExecution.h"

#include <QtCore/QString>

#include <optional>

namespace SparkleLauncher
{
	struct LauncherOperationRequest
	{
		QString RunId;
		QString OperationId;
		LauncherOperationInputs Inputs;
		std::optional<MaintenanceOperationPlan> ConfirmedClean;
	};
}
