#include "Gui/Models/LauncherOperationRequestFactory.h"

#include "Gui/App/LauncherSettings.h"

#include <stdexcept>
#include <utility>

namespace SparkleLauncher
{
	LauncherOperationRequest BuildLauncherOperationRequest(const std::filesystem::path& workspaceRoot, const LauncherSettings& settings, const QString& operationId)
	{
		const std::string id = operationId.toStdString();
		if (id == SourceDependencySync.Id)
		{
			return {.OperationId = operationId, .Inputs = SourceDependencySyncRequest{.WorkspaceRoot = workspaceRoot}};
		}
		if (FindLevelOperationDefinition(id) != nullptr)
		{
			return {.OperationId = operationId, .Inputs = LevelOperationRequest{.WorkspaceRoot = workspaceRoot}};
		}
		if (FindLevelRunOperationDefinition(id) != nullptr)
		{
			LevelRunOperationRequest inputs;
			inputs.WorkspaceRoot = workspaceRoot;
			inputs.RunMode = settings.RunMode() == "game" ? LevelRunMode::Game : LevelRunMode::Editor;
			inputs.ProductProfile = inputs.RunMode == LevelRunMode::Game ? settings.GameProfile().toStdString() : settings.EditorProfile().toStdString();
			inputs.GraphicsApi = settings.GraphicsApi().toStdString();
			inputs.CaptureProvider = settings.CaptureProvider();
			inputs.bEnableGpuCrashDebugging = settings.IsGpuCrashDebuggingEnabled();
			if (inputs.bEnableGpuCrashDebugging)
			{
				inputs.ShaderExportPath = settings.ShaderExportPath().toStdWString();
			}
			return {.OperationId = operationId, .Inputs = std::move(inputs)};
		}
		if (FindMaintenanceOperationDefinition(id) != nullptr)
		{
			return {.OperationId = operationId, .Inputs = MaintenanceOperationRequest{.WorkspaceRoot = workspaceRoot}};
		}

		throw std::invalid_argument("Unknown Launcher operation: " + id);
	}

}
