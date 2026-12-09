#include "Gui/Operations/LauncherOperationConfirmation.h"
#include "Gui/Operations/LauncherOperationRequest.h"
#include <QtCore/QStringList>
#include <QtWidgets/QMessageBox>

#include <algorithm>
#include <utility>
#include <vector>

namespace SparkleLauncher
{
	static QString DescribeCleanTargets(const std::vector<MaintenanceCleanStep>& steps)
	{
		QStringList targets;
		for (const auto& step : steps)
		{
			QString target = QString::fromStdWString(step.DestructivePath.wstring());
			if (step.DisplayName != step.DestructivePath.filename().string())
			{
				target.prepend(QString::fromStdString(step.DisplayName) + "\n");
			}
			if (!step.PreviewDetail.empty())
			{
				target += "\n" + QString::fromStdString(step.PreviewDetail);
			}
			for (const auto& preserved : step.PreservedPaths)
			{
				target += "\nPreserved: " + QString::fromStdWString(preserved.wstring());
			}
			targets.push_back(std::move(target));
		}
		return targets.join("\n\n");
	}

	bool ConfirmLauncherRunRequest(QWidget& parent, LauncherOperationRequest& request)
	{
		const auto* clean = std::get_if<MaintenanceOperationRequest>(&request.Inputs);
		if (!clean || clean->bDestructiveActionConfirmed || request.ConfirmedClean)
		{
			return true;
		}

		auto plan = PlanLauncherOperation("workspace.clean", *clean);
		if (plan.Operation.Failure)
		{
			QMessageBox::warning(&parent, "Clean targets could not be resolved", QString::fromStdString(plan.Operation.Failure->Summary));
			return false;
		}

		const bool bCustomCleanRequested = clean->bCleanLevelContent || !clean->RequestedCleanTargets.empty();
		const QString workspacePath = QString::fromStdWString(plan.Request.WorkspaceRoot.wstring());
		QString message = QString("Remove the generated outputs from this workspace?\n\n%1\n\nShow Details lists the paths to remove.").arg(workspacePath);
		if (clean->bCleanLevelContent)
		{
			message += "\n\nThis also disables catalog selection for all levels except Empty.";
		}
		else if (!bCustomCleanRequested && std::ranges::find(clean->RequestedCleanScopes, CleanScope::All) != clean->RequestedCleanScopes.end())
		{
			message += "\n\nAll also removes downloaded third-party sources. Run Sync Code before rebuilding.";
		}

		QMessageBox confirmation(QMessageBox::Question, bCustomCleanRequested ? "Confirm Action Clean" : "Confirm Clean Workspace", message, QMessageBox::Ok | QMessageBox::Cancel, &parent);
		confirmation.setDetailedText(DescribeCleanTargets(plan.Steps));
		confirmation.setDefaultButton(QMessageBox::Cancel);
		if (confirmation.exec() != QMessageBox::Ok)
		{
			return false;
		}

		plan.bCanRun = true;
		request.ConfirmedClean.emplace(std::move(plan));
		return true;
	}
}
