#pragma once

#include "Gui/Operations/LauncherOperationRequest.h"

#include "SparkleLauncher/BuildWorkspaceOperations.h"

#include <QtCore/QString>

#include <filesystem>

namespace SparkleLauncher
{
	struct ActionCleanTargetRequest;
	class LauncherSettings;

	WorkspaceIde ResolveSelectedWorkspaceIde(const LauncherSettings& settings);
	WorkspaceCompiler ResolveSelectedWorkspaceCompiler(const LauncherSettings& settings);

	BuildWorkspaceOperationRequest BuildWorkspacePlanRequest(const std::filesystem::path& workspaceRoot, const LauncherSettings& settings);

	LauncherOperationRequest BuildLauncherOperationRequest(
	    const std::filesystem::path& workspaceRoot,
	    const LauncherSettings& settings,
	    const QString& operationId);

	ActionCleanTargetRequest BuildActionCleanTargetRequest(
	    const std::filesystem::path& workspaceRoot,
	    const LauncherSettings& settings,
	    const QString& operationId);

	LauncherOperationRequest BuildActionCleanOperationRequest(
	    const std::filesystem::path& workspaceRoot,
	    const LauncherSettings& settings,
	    const QString& operationId);

}
