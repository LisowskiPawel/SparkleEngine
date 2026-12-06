#include "Gui/Pages/Clean/LauncherCleanOptions.h"
#include "Gui/Widgets/LauncherOptionWidgets.h"
#include "Gui/Widgets/LauncherSelectionWidgets.h"
#include "SparkleLauncher/MaintenanceOperations.h"
#include "Gui/App/LauncherSettings.h"

#include <QtCore/QRegularExpression>
#include <QtCore/QStringList>
#include <QtWidgets/QCheckBox>
#include <QtWidgets/QVBoxLayout>
#include <QtWidgets/QWidget>

namespace SparkleLauncher
{
	void BuildLauncherCleanOptions(QVBoxLayout& layout, LauncherSettings& settings, const std::function<void(QWidget*)>& registerFocusable, const std::function<void()>& selectionChanged)
	{
		QStringList selected = settings.CleanScope().split(QRegularExpression("[,;\\n]"), Qt::SkipEmptyParts);
		const auto options = CleanScopeOptions();
		const QString allId = QString::fromUtf8(options.front().Id);
		if (selected.contains(allId))
		{
			for (const auto& option : options.subspan(1))
			{
				selected.push_back(QString::fromUtf8(option.Id));
			}
		}
		auto* cleanLayout = AddOptionGroup(layout, "Choose generated data", QString());
		auto& rows = AddWorkflowScopeSelection(*cleanLayout, "Generated data to clean");
		auto* selectAllBox = AddWorkflowScopeRow(rows, QString::fromUtf8(options.front().Label), allId, {}, {}, selected, registerFocusable);

		QVector<QCheckBox*> scopeBoxes;
		for (const auto& option : options.subspan(1))
		{
			scopeBoxes.push_back(AddWorkflowScopeRow(rows, QString::fromUtf8(option.Label), QString::fromUtf8(option.Id), {}, {}, selected, registerFocusable));
		}
		const auto commitSelection = [&settings, scopeBoxes, allId, selectionChanged](bool bCleanAll)
		{
			const QStringList selected = CollectSelectedScopeValues(scopeBoxes);
			settings.SetCleanScope(bCleanAll ? allId : selected.join(';'));
			selectionChanged();
		};

		ConnectSelectAllScopeBox(selectAllBox, scopeBoxes, layout.parentWidget(), commitSelection);
		commitSelection(selectAllBox->isChecked());
	}
}
