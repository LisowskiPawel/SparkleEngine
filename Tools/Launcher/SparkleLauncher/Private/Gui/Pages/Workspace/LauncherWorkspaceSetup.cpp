#include "Gui/Pages/Workspace/LauncherWorkspaceSetup.h"
#include "Gui/Widgets/LauncherOptionWidgets.h"
#include <utility>

#include "Gui/Widgets/LauncherActionWidgets.h"
#include "Gui/Models/LauncherOperationRequestFactory.h"
#include "Gui/App/LauncherSettings.h"

#include "SparkleLauncher/BuildWorkspaceOperations.h"
#include "SparkleLauncher/CookOperations.h"

#include <QtWidgets/QPushButton>
#include <QtWidgets/QVBoxLayout>

#include <filesystem>

namespace SparkleLauncher
{
	LauncherWorkspaceSetup::LauncherWorkspaceSetup(
	    const std::filesystem::path& workspaceRoot,
	    LauncherSettings& settings,
	    std::function<QString(LauncherOperationRequest, const QString&)> startOperation,
	    QWidget& dialogParent) :
	    QObject(&dialogParent),
	    m_workspaceRoot(workspaceRoot),
	    m_settings(settings),
	    m_startOperation(std::move(startOperation)),
	    m_dialogParent(dialogParent)
	{
	}

	void LauncherWorkspaceSetup::AddBuildEnvironmentStatus(QVBoxLayout& layout, const QString& operationId)
	{
		const auto request = BuildWorkspacePlanRequest(m_workspaceRoot, m_settings);
		const auto plan = PlanLauncherOperation(operationId.toStdString(), request);
		if (operationId == "workspace.sync-code")
		{
			AddDependencyRows(layout, plan.bCanRun);
		}
		if (plan.bCanRun)
		{
			return;
		}

		auto* issues = AddOptionGroup(layout, "Setup needed", {});
		if (plan.Operation.Failure)
		{
			const auto& failure = *plan.Operation.Failure;
			AddStatusRow(*issues, "Workspace", "Blocked", QString::fromStdString(failure.Summary + " " + failure.ExpectedAction), "bad");
			return;
		}
		for (const auto& item : plan.Toolchain.Items)
		{
			if (item.bRequired && item.State != ToolchainItemState::Found && !item.Detail.empty())
			{
				AddStatusRow(*issues, QString::fromStdString(item.DisplayName), "Blocked", QString::fromStdString(item.Detail), "bad");
				return;
			}
		}
		if (!plan.ReadinessMessages.empty())
		{
			AddStatusRow(*issues, "Workspace", "Blocked", QString::fromStdString(plan.ReadinessMessages.back()), "bad");
		}
	}

	void LauncherWorkspaceSetup::AddCookEnvironmentStatus(QVBoxLayout& layout)
	{
		const LauncherOperationRequest operationRequest = BuildLauncherOperationRequest(m_workspaceRoot, m_settings, "cook.workspace");
		const auto& cookRequest = std::get<CookOperationRequest>(operationRequest.Inputs);
		const CookOperationPlan cookPlan = PlanLauncherOperation("cook.workspace", cookRequest);
		if (cookPlan.bCanRun || cookPlan.ReadinessMessages.empty())
		{
			return;
		}

		const auto detail = QString::fromStdString(cookPlan.ReadinessMessages.back());
		const bool bCanPrepareTools = detail.startsWith("Cook tool");
		auto* issues = AddOptionGroup(layout, "Setup needed", QString());
		AddStatusRow(*issues, "Cook selection", "Blocked", detail, "bad", bCanPrepareTools ? CreateBuildCookingToolsButton() : nullptr);
	}

	QPushButton* LauncherWorkspaceSetup::CreateBuildCookingToolsButton()
	{
		const QString title = "Build Cooking Tools";
		auto* button = new QPushButton(&m_dialogParent);
		ApplyStatusActionButtonPresentation(*button, "Build", "warning");
		button->setAccessibleName(title);
		emit FocusableWidgetCreated(button);
		connect(
		    button,
		    &QPushButton::clicked,
		    this,
		    [this, title]()
		    {
			    auto request = BuildLauncherOperationRequest(m_workspaceRoot, m_settings, "cook.tools.prepare");
			    m_startOperation(std::move(request), title);
		    });

		return button;
	}
}
