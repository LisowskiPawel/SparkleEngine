#include "Gui/Pages/Scenes/LauncherSceneCatalog.h"
#include "Gui/Pages/Workspace/LauncherWorkspaceSetup.h"
#include "Gui/Shell/LauncherMainWindow.h"

#include "Gui/Shell/LauncherActivityPanel.h"
#include "Gui/App/LauncherSettings.h"

namespace SparkleLauncher
{
	void LauncherMainWindow::DisplayOperationFinished(const QString& runId, const OperationRecord& result)
	{
		const bool bSucceeded = result.Status == OperationStatus::Succeeded;
		if (bSucceeded && !result.ShaderExportPath.empty())
		{
			m_settings.SetShaderExportPath(QString::fromStdWString(result.ShaderExportPath.wstring()));
		}
		m_activityPanel->DisplayOperationFinished(runId, result);
		m_workspaceSetup->CompleteDependencySync(runId);

		const bool bSceneStatusHandled = m_sceneCatalog->CompleteOperation(runId, QString::fromStdString(result.Id));
		if (bSceneStatusHandled)
		{
			UpdateRunAvailability();
		}
		else
		{
			ScheduleUiRefresh(true);
		}
	}
}
