#include "Gui/Pages/Workspace/LauncherWorkspaceSetup.h"
#include "Gui/Widgets/LauncherOptionWidgets.h"
#include <utility>

#include "Gui/Widgets/LauncherActionWidgets.h"
#include "Gui/Widgets/LauncherLayoutWidgets.h"
#include "Gui/Models/LauncherOperationRequestFactory.h"
#include "Gui/Models/LauncherContentModel.h"
#include "Gui/App/LauncherSettings.h"

#include "SparkleLauncher/BuildWorkspaceOperations.h"
#include "SparkleLauncher/CookOperations.h"

#include <QtWidgets/QLabel>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QVBoxLayout>

#include <filesystem>

namespace SparkleLauncher
{
	LauncherWorkspaceSetup::LauncherWorkspaceSetup(
	    const std::filesystem::path& workspaceRoot,
	    LauncherContentModel& contentModel,
	    LauncherSettings& settings,
	    std::function<QString(LauncherOperationRequest, const QString&)> startOperation,
	    QWidget& dialogParent) :
	    QObject(&dialogParent),
	    m_workspaceRoot(workspaceRoot),
	    m_contentModel(contentModel),
	    m_settings(settings),
	    m_startOperation(std::move(startOperation)),
	    m_dialogParent(dialogParent)
	{
	}

	void LauncherWorkspaceSetup::ResetWidgets()
	{
		m_sourceDependencyRows.clear();
	}

	bool LauncherWorkspaceSetup::CompleteOperation(const QString& runId)
	{
		const auto completedRuns = m_sourceDependencyRunIds.removeIf([&runId](const auto& dependencyRun) { return dependencyRun.value() == runId; });
		const bool bChanged = completedRuns > 0;
		m_cleaningSourceDependencyRunIds.remove(runId);
		if (bChanged)
		{
			RefreshSourceDependencyRows();
		}
		return bChanged;
	}

	void LauncherWorkspaceSetup::AddBuildEnvironmentStatus(QVBoxLayout& layout, const QString& operationId)
	{
		if (operationId.startsWith("cook.") && operationId != "cook.tools.prepare")
		{
			AddCookEnvironmentStatus(layout, operationId);
			return;
		}

		const auto request = BuildWorkspacePlanRequest(m_workspaceRoot, m_contentModel, m_settings);
		const auto plan = PlanLauncherOperation(operationId.toStdString(), request);
		if (!plan.bCanRun)
		{
			auto* issues = AddOptionGroup(layout, "Setup needed", QString());
			bool bReportedTool = false;
			for (const auto& item : plan.Toolchain.Items)
			{
				if (item.bRequired && item.State != ToolchainItemState::Found)
				{
					AddStatusRow(*issues, QString::fromStdString(item.DisplayName), "Blocked", QString::fromStdString(item.Detail), "bad");
					bReportedTool = true;
				}
			}

			if (plan.Operation.Failure)
			{
				const auto& failure = *plan.Operation.Failure;
				const auto detail = QString::fromStdString(failure.Summary + " " + failure.ExpectedAction);
				AddStatusRow(*issues, "Workspace", "Blocked", detail, "bad");
			}
			else if (!bReportedTool && !plan.ReadinessMessages.empty())
			{
				AddStatusRow(*issues, "Workspace", "Blocked", QString::fromStdString(plan.ReadinessMessages.back()), "bad");
			}
		}

		if (operationId == "workspace.sync-code")
		{
			auto* dependencies = AddOptionGroup(layout, "Source dependencies", QString());
			AddSyncDependencies(*dependencies, false);
			dependencies->addWidget(CreateSectionLabel("Optional source dependencies"));
			AddSyncDependencies(*dependencies, true);
		}
	}

	void LauncherWorkspaceSetup::AddCookEnvironmentStatus(QVBoxLayout& layout, const QString& operationId)
	{
		const LauncherOperationRequest operationRequest = BuildLauncherOperationRequest(m_workspaceRoot, m_contentModel, m_settings, operationId);
		const auto& cookRequest = std::get<CookOperationRequest>(operationRequest.Inputs);
		const CookOperationPlan cookPlan = PlanLauncherOperation(operationId.toStdString(), cookRequest);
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
			    auto request = BuildLauncherOperationRequest(m_workspaceRoot, m_contentModel, m_settings, "cook.tools.prepare");
			    m_startOperation(std::move(request), title);
		    });

		return button;
	}
}
