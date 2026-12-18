#pragma once

#include "Gui/Style/LauncherIconLibrary.h"
#include "Gui/Operations/LauncherOperationRequest.h"

#include <QtCore/QPointer>
#include <QtCore/QString>
#include <QtCore/QVector>
#include <QtWidgets/QMainWindow>

#include <filesystem>

class QComboBox;

namespace SparkleLauncher
{
	class LauncherBackend;
	class LauncherSettings;
	class LauncherActivityPanel;
	class LauncherSceneCatalog;

	class LauncherMainWindow final : public QMainWindow
	{
		Q_OBJECT

	public:
		LauncherMainWindow(std::filesystem::path workspaceRoot, LauncherSettings& settings, LauncherBackend& backend, QWidget* parent = nullptr);

	private slots:
		void RefreshContent();
		void HandleApplicationStateChanged(Qt::ApplicationState state);
		void DisplayOperationFinished(const QString& runId, const OperationRecord& result);

	private:
		void InitializeQuickStart(QWidget& parent);
		QWidget* CreateQuickStart(QWidget* parent);
		QWidget* CreateFooterContextPanel(QWidget* parent);
		QComboBox* CreateContextCombo(void (LauncherSettings::*setter)(const QString&));
		void RefreshCaptureSelector();
		void ScheduleUiRefresh();
		void RegisterFocusable(QWidget* widget);
		void ConfigureTabOrder();
		QString StartOperation(LauncherOperationRequest request, const QString& title);

		std::filesystem::path m_workspaceRoot;
		LauncherSettings& m_settings;
		LauncherBackend& m_backend;
		LauncherIconLibrary m_icons;
		LauncherSceneCatalog* m_sceneCatalog = nullptr;
		QVector<QPointer<QWidget>> m_tabOrderWidgets;
		QComboBox* m_captureProviderCombo = nullptr;
		LauncherActivityPanel* m_activityPanel = nullptr;
		bool m_bUiRefreshQueued = false;
		qint64 m_lastActivationRefreshMs = 0;
		int m_nextRunIndex = 0;
	};
}
