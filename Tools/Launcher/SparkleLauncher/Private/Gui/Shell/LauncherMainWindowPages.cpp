#include "Gui/Shell/LauncherMainWindow.h"
#include "Gui/Pages/Scenes/LauncherSceneCatalog.h"
#include "Gui/Pages/Workspace/LauncherWorkspaceSetup.h"
#include "Gui/Pages/Build/LauncherBuildOptions.h"
#include "Gui/Pages/Cook/LauncherCookOptions.h"
#include "Gui/Pages/Clean/LauncherCleanOptions.h"

namespace SparkleLauncher
{
	void LauncherMainWindow::AddOptionsForOperation(QVBoxLayout& layout, const QString& operationId)
	{
		if (operationId == "workspace.build")
		{
			BuildLauncherBuildOptions(layout, m_settings, [this](QWidget* widget) { RegisterFocusable(widget); }, [this]() { UpdateRunAvailability(); });
			m_workspaceSetup->AddBuildEnvironmentStatus(layout, operationId);
			return;
		}

		if (operationId == "cook.workspace")
		{
			BuildLauncherCookOptions(layout, m_settings, [this](QWidget* widget) { RegisterFocusable(widget); }, [this]() { UpdateRunAvailability(); });
			m_workspaceSetup->AddCookEnvironmentStatus(layout);
			return;
		}

		if (operationId == "workspace.sync-code")
		{
			m_workspaceSetup->AddBuildEnvironmentStatus(layout, operationId);
			return;
		}

		if (operationId == "workspace.clean")
		{
			BuildLauncherCleanOptions(layout, m_settings, [this](QWidget* widget) { RegisterFocusable(widget); }, [this]() { UpdateRunAvailability(); });
		}
	}
}
