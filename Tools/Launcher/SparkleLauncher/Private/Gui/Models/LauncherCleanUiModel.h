#pragma once

#include "SparkleLauncher/MaintenanceOperations.h"

#include <QtCore/QString>

#include <optional>
#include <vector>

namespace SparkleLauncher
{

	std::optional<std::vector<CleanScope>> ParseCleanScopeSelection(const QString& scopeSelection);
	QString CleanScopeSelectionError(const QString& scopeSelection);
	bool CleanScopeSelectionRequiresContent(const QString& scopeSelection);
}
