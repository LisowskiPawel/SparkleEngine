#include "Gui/Shell/LauncherMainWindow.h"

#include "Gui/App/LauncherBackend.h"
#include "Gui/Pages/Scenes/LauncherSceneCatalog.h"
#include "Gui/Shell/LauncherActivityPanel.h"

#include <utility>

namespace SparkleLauncher
{
	QString LauncherMainWindow::StartOperation(LauncherOperationRequest request, const QString& title)
	{
		const auto runId = QStringLiteral("run-%1").arg(++m_nextRunIndex, 4, 10, QChar('0'));
		request.RunId = runId;
		m_activityPanel->RegisterRun(runId, title);
		m_backend.RunOperation(std::move(request));
		return runId;
	}

	void LauncherMainWindow::DisplayOperationFinished(const QString& runId, const OperationRecord& result)
	{
		m_activityPanel->DisplayOperationFinished(runId, result);
		m_sceneCatalog->CompleteOperation(runId);
		ScheduleUiRefresh();
	}
}
