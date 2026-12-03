#include "Gui/Pages/Clean/LauncherCleanOptions.h"
#include "Gui/Widgets/LauncherOptionWidgets.h"
#include "Gui/Widgets/LauncherSelectionWidgets.h"
#include "SparkleLauncher/MaintenanceOperations.h"
#include "Gui/App/LauncherSettings.h"
#include "Gui/Style/LauncherUiDesign.h"

#include <QtCore/QRegularExpression>
#include <QtCore/QStringList>
#include <QtWidgets/QCheckBox>
#include <QtWidgets/QFrame>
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
		auto* selectionPanel = new QFrame(cleanLayout->parentWidget());
		selectionPanel->setObjectName("WorkflowSelectionPanel");
		selectionPanel->setAccessibleName("Generated data to clean");
		selectionPanel->setMinimumWidth(LauncherUi::ScopeSelection::ContentMinWidth);
		selectionPanel->setMaximumWidth(LauncherUi::ScopeSelection::ContentMaxWidth);
		auto* selectionLayout = new QVBoxLayout(selectionPanel);
		selectionLayout->setContentsMargins(0, 0, 0, 0);
		selectionLayout->setSpacing(0);
		QVector<QCheckBox*> selectAllBoxes;
		AddWorkflowScopeRow(*selectionLayout, QString::fromUtf8(options.front().Label), allId, {}, {}, true, selected, selectAllBoxes, registerFocusable);

		QCheckBox* selectAllBox = selectAllBoxes.front();
		QVector<QCheckBox*> scopeBoxes;
		for (const auto& option : options.subspan(1))
		{
			AddWorkflowScopeRow(*selectionLayout, QString::fromUtf8(option.Label), QString::fromUtf8(option.Id), {}, {}, true, selected, scopeBoxes, registerFocusable);
		}
		cleanLayout->addWidget(selectionPanel);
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
