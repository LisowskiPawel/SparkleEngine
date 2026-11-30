#include "Gui/Operations/LauncherOperationConfirmation.h"
#include "Gui/Operations/LauncherOperationRequest.h"
#include <QtCore/QStringList>
#include <QtWidgets/QMessageBox>

#include <utility>
#include <vector>

namespace SparkleLauncher
{
	static QString DescribeCleanTargets(const std::vector<MaintenanceCleanStep>& steps)
	{
		QStringList targets;
		for (const auto& step : steps)
		{
			QString target = QString::fromStdString(step.DisplayName) + "\n" + QString::fromStdWString(step.DestructivePath.wstring());
			if (!step.PreviewDetail.empty())
			{
				target += "\n" + QString::fromStdString(step.PreviewDetail);
			}
			if (!step.PreservedPath.empty())
			{
				target += "\nPreserved: " + QString::fromStdWString(step.PreservedPath.wstring());
			}
			if (step.CleanBehavior == MaintenanceCleanBehavior::RemoveRootGeneratedFiles)
			{
				target += "\nOnly recognized root CMake and IDE generated files.";
			}
			targets.push_back(std::move(target));
		}
		return "Targets to clean:\n\n" + targets.join("\n\n");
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
		QString message = DescribeCleanTargets(plan.Steps);
		message += bCustomCleanRequested ? "\n\nThis removes only the generated outputs mapped to the selected action. Continue?"
		                                 : "\n\nThis removes generated files for the selected scope. Continue?";

		if (clean->bCleanLevelContent)
		{
			message += "\n\nThis also disables catalog selection for all levels except Empty.";
		}

		const QMessageBox::StandardButton result = QMessageBox::question(
		    &parent,
		    bCustomCleanRequested ? "Confirm Action Clean" : "Confirm Clean Workspace",
		    message,
		    QMessageBox::Ok | QMessageBox::Cancel,
		    QMessageBox::Cancel);

		if (result != QMessageBox::Ok)
		{
			return false;
		}

		plan.bCanRun = true;
		request.ConfirmedClean.emplace(std::move(plan));
		return true;
	}
}
