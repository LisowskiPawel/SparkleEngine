#include "Gui/Pages/Clean/LauncherCleanOptions.h"

#include "Gui/App/LauncherSettings.h"
#include "Gui/Style/LauncherUiDesign.h"
#include "Gui/Widgets/LauncherOptionWidgets.h"

#include <QtCore/QSignalBlocker>
#include <QtWidgets/QCheckBox>
#include <QtWidgets/QFrame>
#include <QtWidgets/QStyle>
#include <QtWidgets/QVBoxLayout>

#include <algorithm>
#include <utility>
#include <vector>

namespace SparkleLauncher
{
	static QCheckBox& AddCleanScope(QVBoxLayout& layout, const CleanScopeOption& option, const std::function<void(QWidget*)>& registerFocusable)
	{
		auto* row = new QFrame(layout.parentWidget());
		row->setObjectName("WorkflowScopeRow");
		auto* rowLayout = new QVBoxLayout(row);
		rowLayout->setContentsMargins(LauncherUi::ScopeSelection::RowMargins);
		auto* box = new QCheckBox(QString::fromUtf8(option.Label), row);
		box->setObjectName("WorkflowScopeCheckBox");
		registerFocusable(box);
		rowLayout->addWidget(box);
		layout.addWidget(row);
		return *box;
	}

	static void UpdateScopeAppearance(QCheckBox& box)
	{
		auto* row = box.parentWidget();
		row->setProperty("Selected", box.isChecked());
		row->style()->unpolish(row);
		row->style()->polish(row);
	}

	void BuildLauncherCleanOptions(QVBoxLayout& layout, LauncherSettings& settings, const std::function<void(QWidget*)>& registerFocusable)
	{
		auto* group = AddOptionGroup(layout, "Choose generated data", {});
		auto* panel = new QFrame(group->parentWidget());
		panel->setObjectName("WorkflowSelectionPanel");
		panel->setAccessibleName("Generated data to clean");
		panel->setMinimumWidth(LauncherUi::ScopeSelection::ContentMinWidth);
		panel->setMaximumWidth(LauncherUi::ScopeSelection::ContentMaxWidth);
		auto* rows = new QVBoxLayout(panel);
		rows->setContentsMargins(0, 0, 0, 0);
		rows->setSpacing(0);
		group->addWidget(panel);

		const auto options = CleanScopeOptions();
		auto& all = AddCleanScope(*rows, options.front(), registerFocusable);
		const auto& selected = settings.CleanScopes();
		const bool bAllSelected = std::ranges::find(selected, CleanScope::All) != selected.end();
		all.setChecked(bAllSelected);
		UpdateScopeAppearance(all);

		std::vector<std::pair<CleanScope, QCheckBox*>> boxes;
		for (const auto& option : options.subspan(1))
		{
			auto& box = AddCleanScope(*rows, option, registerFocusable);
			box.setChecked(bAllSelected || std::ranges::find(selected, option.Scope) != selected.end());
			UpdateScopeAppearance(box);
			boxes.emplace_back(option.Scope, &box);
		}

		const auto updateSelection = [&all, &settings, boxes]
		{
			std::vector<CleanScope> selectedScopes;
			for (const auto& [scope, box] : boxes)
			{
				UpdateScopeAppearance(*box);
				if (box->isChecked())
				{
					selectedScopes.push_back(scope);
				}
			}
			const QSignalBlocker blocker(&all);
			all.setChecked(selectedScopes.size() == boxes.size());
			UpdateScopeAppearance(all);
			settings.SetCleanScopes(all.isChecked() ? std::vector{CleanScope::All} : std::move(selectedScopes));
		};
		for (const auto& [scope, box] : boxes)
		{
			QObject::connect(box, &QCheckBox::toggled, &all, updateSelection);
		}
		QObject::connect(
		    &all,
		    &QCheckBox::toggled,
		    &all,
		    [boxes, updateSelection](bool bChecked)
		    {
			    for (const auto& [scope, box] : boxes)
			    {
				    const QSignalBlocker blocker(box);
				    box->setChecked(bChecked);
			    }
			    updateSelection();
		    });
	}
}
