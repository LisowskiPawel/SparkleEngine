#pragma once

#include "Gui/Operations/LauncherOperationRequest.h"

#include <QtCore/QString>

#include <filesystem>

namespace SparkleLauncher
{
	class LauncherSettings;

	LauncherOperationRequest BuildLauncherOperationRequest(const std::filesystem::path& workspaceRoot, const LauncherSettings& settings, const QString& operationId);

}
