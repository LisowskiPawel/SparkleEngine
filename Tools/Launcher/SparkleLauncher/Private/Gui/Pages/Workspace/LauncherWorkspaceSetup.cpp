#include "Gui/Pages/Workspace/LauncherWorkspaceSetup.h"

#include "Gui/Widgets/LauncherOptionWidgets.h"

#include <utility>

namespace SparkleLauncher
{
	LauncherWorkspaceSetup::LauncherWorkspaceSetup(const std::filesystem::path& workspaceRoot, std::function<QString(LauncherOperationRequest, const QString&)> startOperation, QWidget& dialogParent) :
	    QObject(&dialogParent),
	    m_workspaceRoot(workspaceRoot),
	    m_startOperation(std::move(startOperation))
	{
	}

	void LauncherWorkspaceSetup::AddDependencyOptions(QVBoxLayout& layout)
	{
		const auto plan = PlanLauncherOperation(SourceDependencySync.Id, SourceDependencySyncRequest{.WorkspaceRoot = m_workspaceRoot});
		AddDependencyRows(layout, plan.bCanRun);
		if (!plan.bCanRun)
		{
			const auto& detail = plan.Operation.Failure ? plan.Operation.Failure->Summary : plan.ReadinessMessages.back();
			auto* issues = AddOptionGroup(layout, "Setup needed", {});
			AddStatusRow(*issues, "Workspace", "Blocked", QString::fromStdString(detail), "bad");
		}
	}
}
