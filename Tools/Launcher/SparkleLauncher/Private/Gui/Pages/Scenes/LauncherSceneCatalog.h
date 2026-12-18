#pragma once

#include "Gui/Operations/LauncherOperationRequest.h"
#include "Gui/Models/LauncherLevelUiModel.h"
#include <QtCore/QObject>
#include <QtCore/QPointer>
#include <QtWidgets/QWidget>
#include <filesystem>
#include <functional>

class QLabel;
class QPushButton;
class QVBoxLayout;
class QScrollArea;

namespace SparkleLauncher
{
	class LauncherSettings;
	class LauncherSceneView;

	class LauncherSceneCatalog final : public QObject
	{
		Q_OBJECT

	public:
		LauncherSceneCatalog(
		    const std::filesystem::path& workspaceRoot,
		    LauncherSettings& settings,
		    std::function<QString(LauncherOperationRequest, const QString&)> startOperation,
		    QWidget& dialogParent);
		~LauncherSceneCatalog() override;
		void AddSceneSelection(QVBoxLayout& layout, QScrollArea& scrollArea);
		void Refresh();
		void CompleteOperation(const QString& runId);

	signals:
		void CatalogReloadRequested();
		void FocusableWidgetCreated(QWidget* widget);

	private:
		void DispatchAction(const QString& levelId, LauncherLevelAction action);

		const std::filesystem::path& m_workspaceRoot;
		LauncherSettings& m_settings;
		std::function<QString(LauncherOperationRequest, const QString&)> m_startOperation;
		QWidget& m_dialogParent;
		QString m_openingRunId;
		QString m_openingLevelId;
		LauncherLevelUiModel m_levelModel;
		QPointer<LauncherSceneView> m_view;
		QPointer<QLabel> m_catalogMessage;
		QPointer<QPushButton> m_reloadCatalogButton;
	};
}
