#include "Gui/Pages/Workspace/LauncherWorkspaceSetup.h"

#include "Gui/Models/LauncherOperationRequestFactory.h"
#include "Gui/Widgets/LauncherActionWidgets.h"
#include "Gui/Widgets/LauncherOptionWidgets.h"
#include "SparkleLauncher/SourceDependencyState.h"

#include <QtGui/QAction>
#include <QtGui/QClipboard>
#include <QtGui/QGuiApplication>
#include <QtWidgets/QLabel>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QVBoxLayout>

#include <algorithm>
#include <utility>

namespace SparkleLauncher
{
	static QString DependencyStatusText(SourceDependencyCacheState state)
	{
		switch (state)
		{
			case SourceDependencyCacheState::Available:
				return "Available";
			case SourceDependencyCacheState::Missing:
				return "Missing";
			case SourceDependencyCacheState::Incomplete:
				return "Incomplete";
			case SourceDependencyCacheState::Unavailable:
				return "Unavailable";
		}
		return {};
	}

	static QString DependencyDetails(const SourceDependencyObservation& observation)
	{
		const auto& dependency = observation.Dependency;
		QString details = QString::fromStdString(dependency.Version);
		if (!dependency.ExpectedGitRevision.empty())
		{
			details += "\nSource pin: " + QString::fromStdString(dependency.ExpectedGitRevision);
		}
		if (!observation.Detail.empty())
		{
			details += "\n" + QString::fromStdString(observation.Detail);
		}
		details += dependency.bEnabled ? "\nIncluded in Sync All." : "\nSync separately.";
		return details;
	}

	void LauncherWorkspaceSetup::AddDependencyRows(QVBoxLayout& layout, bool bCanSync)
	{
		m_dependencyRows.clear();
		const auto observations = ObserveSourceDependencies(m_workspaceRoot);
		const auto required = std::ranges::count_if(observations, [](const auto& entry) { return entry.Dependency.bRequired; });
		auto* group = AddOptionGroup(layout, QStringLiteral("Source dependencies (%1)").arg(required), {});
		for (const auto& observation : observations)
		{
			if (observation.Dependency.bRequired)
			{
				AddDependencyRow(*group, observation, bCanSync);
			}
		}

		group->addWidget(CreateSectionLabel(QStringLiteral("Optional source dependencies (%1)").arg(observations.size() - required)));
		for (const auto& observation : observations)
		{
			if (!observation.Dependency.bRequired)
			{
				AddDependencyRow(*group, observation, bCanSync);
			}
		}
	}

	void LauncherWorkspaceSetup::AddDependencyRow(QVBoxLayout& layout, const SourceDependencyObservation& observation, bool bCanSync)
	{
		const auto& dependency = observation.Dependency;
		const QString label = QString::fromStdString(dependency.Label);
		const QString version = QString::fromStdString(dependency.Version).section('+', 0, 0).trimmed();
		const QString details = DependencyDetails(observation);
		const bool bPending = IsDependencySyncPending(dependency);
		const bool bAvailable = observation.State == SourceDependencyCacheState::Available;
		const QString state = bPending ? "running" : bAvailable ? "ok" : "warning";
		auto* button = new QPushButton(layout.parentWidget());
		ApplyStatusActionButtonPresentation(*button, "Sync", bAvailable ? "neutral" : "warning");
		button->setEnabled(bCanSync && !bPending);
		button->setAccessibleName("Sync " + label);
		button->setToolTip(details);
		button->setAccessibleDescription(details);
		auto* status = AddStatusRow(layout, label, bPending ? QStringLiteral("Pending") : DependencyStatusText(observation.State), version, state, button);
		auto* row = status->parentWidget();
		row->setToolTip(details);
		m_dependencyRows.push_back({&dependency, status, button});
		connect(button, &QPushButton::clicked, this, [this, &dependency]() { SyncDependency(dependency); });

		auto* copy = row->addAction(
		    "Copy dependency details",
		    QKeySequence::Copy,
		    row,
		    [label, status, details]() { QGuiApplication::clipboard()->setText(label + "\n" + status->text() + "\n" + details); });
		copy->setShortcutContext(Qt::WidgetWithChildrenShortcut);
		row->setContextMenuPolicy(Qt::ActionsContextMenu);
		emit FocusableWidgetCreated(button);
	}

	void LauncherWorkspaceSetup::SyncDependency(const SourceDependencyEntry& dependency)
	{
		if (IsDependencySyncPending(dependency))
		{
			return;
		}
		auto request = BuildLauncherOperationRequest(m_workspaceRoot, m_contentModel, m_settings, "workspace.sync-code");
		std::get<BuildWorkspaceOperationRequest>(request.Inputs).SourceDependencyId = dependency.Id;
		m_startOperation(std::move(request), "Sync " + QString::fromStdString(dependency.Label));
	}

	bool LauncherWorkspaceSetup::TrackDependencySync(const LauncherOperationRequest& request, const QString& runId)
	{
		if (request.OperationId != "workspace.sync-code")
		{
			return false;
		}

		const auto& inputs = std::get<BuildWorkspaceOperationRequest>(request.Inputs);
		m_dependencySyncs.insert(runId, QString::fromStdString(inputs.SourceDependencyId));
		UpdatePendingDependencyRows();
		return true;
	}

	void LauncherWorkspaceSetup::CompleteDependencySync(const QString& runId)
	{
		m_dependencySyncs.remove(runId);
	}

	bool LauncherWorkspaceSetup::HasPendingDependencySync() const
	{
		return !m_dependencySyncs.isEmpty();
	}

	bool LauncherWorkspaceSetup::IsDependencySyncPending(const SourceDependencyEntry& dependency) const
	{
		const auto id = QString::fromStdString(dependency.Id);
		return std::any_of(m_dependencySyncs.cbegin(), m_dependencySyncs.cend(), [&dependency, &id](const QString& target) { return target.isEmpty() ? dependency.bEnabled : target == id; });
	}

	void LauncherWorkspaceSetup::UpdatePendingDependencyRows()
	{
		for (const auto& row : m_dependencyRows)
		{
			if (row.Status && row.SyncButton && IsDependencySyncPending(*row.Dependency))
			{
				ApplyInlineStatusLabel(*row.Status, "Pending", "running");
				row.SyncButton->setEnabled(false);
			}
		}
	}
}
