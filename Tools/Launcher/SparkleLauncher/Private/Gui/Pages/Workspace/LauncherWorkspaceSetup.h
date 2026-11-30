#pragma once

#include "Gui/Operations/LauncherOperationRequest.h"
#include <QtCore/QHash>
#include <QtCore/QList>
#include <QtCore/QObject>
#include <QtCore/QPointer>
#include <QtCore/QSet>
#include <QtWidgets/QWidget>
#include <filesystem>
#include <functional>

class QLabel;
class QPushButton;
class QVBoxLayout;

namespace SparkleLauncher
{
	class LauncherContentModel;
	class LauncherSettings;
	struct SourceDependencyEntry;

	class LauncherWorkspaceSetup final : public QObject
	{
		Q_OBJECT

	public:
		LauncherWorkspaceSetup(
		    const std::filesystem::path& workspaceRoot,
		    LauncherContentModel& contentModel,
		    LauncherSettings& settings,
		    std::function<QString(LauncherOperationRequest, const QString&)> startOperation,
		    QWidget& dialogParent);
		void AddBuildEnvironmentStatus(QVBoxLayout& layout, const QString& operationId);
		void TrackSourceDependencyRun(const LauncherOperationRequest& request, const QString& runId);
		void ResetWidgets();
		bool CompleteOperation(const QString& runId);

	signals:
		void FocusableWidgetCreated(QWidget* widget);

	private:
		struct SourceDependencyRow final
		{
			QString Id;
			QPointer<QLabel> StatusLabel;
			QPointer<QLabel> DetailLabel;
			QPointer<QPushButton> ActionButton;
		};

		void AddSyncDependencies(QVBoxLayout& layout, bool bOptional);
		void ActivateSourceDependency(const QString& id);
		void RefreshSourceDependencyRows();
		void SyncSourceDependency(const SourceDependencyEntry& dependency);
		void CleanSourceDependency(const SourceDependencyEntry& dependency);
		void AddCookEnvironmentStatus(QVBoxLayout& layout, const QString& operationId);
		QPushButton* CreateBuildCookingToolsButton();

		const std::filesystem::path& m_workspaceRoot;
		LauncherContentModel& m_contentModel;
		LauncherSettings& m_settings;
		std::function<QString(LauncherOperationRequest, const QString&)> m_startOperation;
		QWidget& m_dialogParent;
		QHash<QString, QString> m_sourceDependencyRunIds;
		QList<SourceDependencyRow> m_sourceDependencyRows;
		QSet<QString> m_cleaningSourceDependencyRunIds;
	};
}
