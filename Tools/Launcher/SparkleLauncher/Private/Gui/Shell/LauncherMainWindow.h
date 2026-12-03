#pragma once

#include "Gui/Style/LauncherIconLibrary.h"
#include "Gui/Operations/LauncherOperationRequest.h"

#include <QtCore/QPointer>
#include <QtCore/QString>
#include <QtCore/QStringList>
#include <QtCore/QVector>
#include <QtWidgets/QMainWindow>

#include <cstdint>
#include <filesystem>

class QButtonGroup;
class QComboBox;
class QPushButton;
class QStackedWidget;
class QVBoxLayout;

namespace SparkleLauncher
{
	enum class WorkspaceCompiler : std::uint8_t;
	class LauncherBackend;
	class LauncherContentModel;
	class LauncherSettings;
	class LauncherActivityPanel;
	class LauncherSceneCatalog;
	class LauncherWorkspaceSetup;

	class LauncherMainWindow final : public QMainWindow
	{
		Q_OBJECT

	public:
		LauncherMainWindow(std::filesystem::path workspaceRoot, LauncherContentModel& contentModel, LauncherSettings& settings, LauncherBackend& backend, QWidget* parent = nullptr);

		void SetStartupNotice(const QString& message);

	private slots:
		void RefreshContent();
		void HandleApplicationStateChanged(Qt::ApplicationState state);
		void RunSelectedOperation();
		void CleanSelectedOperation();
		void DisplayOperationStarted(const QString& runId);
		void AppendOperationOutput(const QString& runId, const QString& outputText);
		void UpdateOperationProgress(const QString& runId, const QString& phase, quint64 completed, quint64 total);
		void DisplayOperationFinished(const QString& runId, const OperationRecord& result);

	private:
		void InitializeWorkflowPresentation(QWidget& parent);
		QWidget* CreateWorkflowSurface(QWidget* parent);
		QWidget* CreateOptionsPanel(QWidget* parent);
		QWidget* CreateOptionsPage(const QString& operationId, QWidget* parent);
		QWidget* CreateFooterContextPanel(QWidget* parent);
		QComboBox* CreateContextCombo(void (LauncherSettings::*setter)(const QString&));
		void RefreshContextSelectors();
		void AddOptionsForOperation(QVBoxLayout& layout, const QString& operationId);
		QWidget* FindOptionsPage(const QString& operationId) const;
		void ShowOptionsPage(const QString& operationId);
		void RebuildOptionsPages();
		void ScheduleUiRefresh(bool bRefreshContent);
		void ApplyScheduledUiRefresh();
		void RegisterFocusable(QWidget* widget);
		void ConfigureTabOrder();
		void UpdateRunAvailability();
		void UpdateWorkflowRunAvailability(const QString& operationId);
		QString DisplayNameForOperation(const QString& operationId) const;
		bool OperationNeedsContent(const QString& operationId) const;
		QString CreateRunId();
		QString StartOperation(LauncherOperationRequest request, const QString& title);
		QString SelectedOperationId() const;
		void ShowSelectedWorkflow();

		std::filesystem::path m_workspaceRoot;
		LauncherContentModel& m_contentModel;
		LauncherSettings& m_settings;
		LauncherBackend& m_backend;
		LauncherIconLibrary m_icons;
		QButtonGroup* m_workflowButtons = nullptr;
		LauncherSceneCatalog* m_sceneCatalog = nullptr;
		LauncherWorkspaceSetup* m_workspaceSetup = nullptr;
		QVector<QPointer<QWidget>> m_tabOrderWidgets;
		QComboBox* m_runModeCombo = nullptr;
		QComboBox* m_buildConfigurationCombo = nullptr;
		QComboBox* m_workspaceCompilerCombo = nullptr;
		QComboBox* m_workspaceIdeCombo = nullptr;
		QComboBox* m_graphicsApiCombo = nullptr;
		QComboBox* m_captureProviderCombo = nullptr;
		QComboBox* m_shaderBackendCombo = nullptr;
		QStackedWidget* m_optionsStack = nullptr;
		QPushButton* m_cleanButton = nullptr;
		QPushButton* m_runButton = nullptr;
		LauncherActivityPanel* m_activityPanel = nullptr;
		bool m_bIsApplyingUiRefresh = false;
		bool m_bUiRefreshQueued = false;
		bool m_bRefreshContentRequested = false;
		qint64 m_lastActivationRefreshMs = 0;
		int m_nextRunIndex = 0;
	};
}
