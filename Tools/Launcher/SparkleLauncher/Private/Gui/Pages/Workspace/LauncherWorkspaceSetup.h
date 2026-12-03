#pragma once

#include "Gui/Operations/LauncherOperationRequest.h"
#include <QtCore/QHash>
#include <QtCore/QObject>
#include <QtCore/QPointer>
#include <QtWidgets/QWidget>
#include <filesystem>
#include <functional>
#include <vector>

class QLabel;
class QPushButton;
class QVBoxLayout;

namespace SparkleLauncher
{
	class LauncherContentModel;
	class LauncherSettings;
	struct SourceDependencyEntry;
	struct SourceDependencyObservation;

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
		bool TrackDependencySync(const LauncherOperationRequest& request, const QString& runId);
		void CompleteDependencySync(const QString& runId);
		bool HasPendingDependencySync() const;

	signals:
		void FocusableWidgetCreated(QWidget* widget);

	private:
		struct DependencyRow
		{
			const SourceDependencyEntry* Dependency;
			QPointer<QLabel> Status;
			QPointer<QPushButton> SyncButton;
		};

		void AddDependencyRows(QVBoxLayout& layout, bool bCanSync);
		void AddDependencyRow(QVBoxLayout& layout, const SourceDependencyObservation& observation, bool bCanSync);
		bool IsDependencySyncPending(const SourceDependencyEntry& dependency) const;
		void UpdatePendingDependencyRows();
		void SyncDependency(const SourceDependencyEntry& dependency);
		void AddCookEnvironmentStatus(QVBoxLayout& layout, const QString& operationId);
		QPushButton* CreateBuildCookingToolsButton();

		const std::filesystem::path& m_workspaceRoot;
		LauncherContentModel& m_contentModel;
		LauncherSettings& m_settings;
		std::function<QString(LauncherOperationRequest, const QString&)> m_startOperation;
		QWidget& m_dialogParent;
		QHash<QString, QString> m_dependencySyncs;
		std::vector<DependencyRow> m_dependencyRows;
	};
}
