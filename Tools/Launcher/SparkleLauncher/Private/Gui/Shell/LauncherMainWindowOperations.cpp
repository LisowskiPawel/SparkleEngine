#include "Gui/Models/LauncherCleanUiModel.h"
#include "Gui/Pages/Scenes/LauncherSceneCatalog.h"
#include "Gui/Operations/LauncherOperationConfirmation.h"
#include "Gui/Shell/LauncherMainWindow.h"
#include "Gui/Pages/Workspace/LauncherWorkspaceSetup.h"

#include "Gui/Shell/LauncherActivityPanel.h"
#include "Gui/App/LauncherBackend.h"
#include "Gui/Models/LauncherOperationRequestFactory.h"
#include "Gui/App/LauncherSettings.h"

#include <utility>

namespace SparkleLauncher
{
	void LauncherMainWindow::RunSelectedOperation()
	{
		const QString operationId = SelectedOperationId();
		if (operationId == SceneWorkflowId)
		{
			m_sceneCatalog->SyncAllLevels();
			return;
		}

		auto request = BuildLauncherOperationRequest(m_workspaceRoot, m_settings, operationId);
		if (operationId == "workspace.clean")
		{
			const auto cleanScope = m_settings.CleanScope();
			auto scopes = ParseCleanScopeSelection(cleanScope);
			if (!scopes)
			{
				m_activityPanel->ShowMessage(CleanScopeSelectionError(cleanScope));
				return;
			}
			std::get<MaintenanceOperationRequest>(request.Inputs).RequestedCleanScopes = std::move(*scopes);
		}

		if (!ConfirmLauncherRunRequest(*this, request))
		{
			return;
		}

		const QString title = DisplayNameForOperation(operationId);
		StartOperation(std::move(request), title);
	}

	void LauncherMainWindow::CleanSelectedOperation()
	{
		const QString operationId = SelectedOperationId();
		if (operationId == SceneWorkflowId)
		{
			m_sceneCatalog->CleanAllLevels();
			return;
		}

		if (!SupportsActionSpecificClean(operationId.toStdString()))
		{
			return;
		}

		LauncherOperationRequest request = BuildActionCleanOperationRequest(m_workspaceRoot, m_settings, operationId);

		if (std::get<MaintenanceOperationRequest>(request.Inputs).RequestedCleanTargets.empty())
		{
			m_activityPanel->ShowMessage("No generated outputs were resolved for this workflow.");
			return;
		}

		if (!ConfirmLauncherRunRequest(*this, request))
		{
			return;
		}

		StartOperation(std::move(request), "Clean " + DisplayNameForOperation(operationId));
	}

	QString LauncherMainWindow::DisplayNameForOperation(const QString& operationId) const
	{
		const auto displayName = FindLauncherOperationDisplayName(operationId.toStdString());
		return displayName ? QString::fromUtf8(displayName->data(), static_cast<qsizetype>(displayName->size())) : operationId;
	}

	QString LauncherMainWindow::CreateRunId()
	{
		return QStringLiteral("run-%1").arg(++m_nextRunIndex, 4, 10, QChar('0'));
	}

	QString LauncherMainWindow::StartOperation(LauncherOperationRequest request, const QString& title)
	{
		if (request.RunId.isEmpty())
		{
			request.RunId = CreateRunId();
		}
		const QString runId = request.RunId;
		m_activityPanel->RegisterRun(request.RunId, title);
		if (m_workspaceSetup->TrackDependencySync(request, runId))
		{
			UpdateRunAvailability();
		}
		m_backend.RunOperation(std::move(request));
		return runId;
	}

	void LauncherMainWindow::DisplayOperationFinished(const QString& runId, const OperationRecord& result)
	{
		const bool bSucceeded = result.Status == OperationStatus::Succeeded;
		if (bSucceeded && !result.ShaderExportPath.empty())
		{
			m_settings.SetShaderExportPath(QString::fromStdWString(result.ShaderExportPath.wstring()));
		}
		m_activityPanel->DisplayOperationFinished(runId, result);
		m_workspaceSetup->CompleteDependencySync(runId);

		if (m_sceneCatalog->CompleteOperation(runId, QString::fromStdString(result.Id)))
		{
			UpdateRunAvailability();
		}
		else
		{
			ScheduleUiRefresh(true);
		}
	}
}
