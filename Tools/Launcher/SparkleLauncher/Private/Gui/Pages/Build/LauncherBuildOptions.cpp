#include "Gui/Pages/Build/LauncherBuildOptions.h"
#include "Gui/Widgets/LauncherOptionWidgets.h"
#include "Gui/Widgets/LauncherSelectionWidgets.h"
#include "Gui/App/LauncherSettings.h"

#include <QtCore/QRegularExpression>
#include <QtCore/QStringList>
#include <QtWidgets/QVBoxLayout>

namespace SparkleLauncher
{
	void BuildLauncherBuildOptions(QVBoxLayout& layout, LauncherSettings& settings, const std::function<void(QWidget*)>& registerFocusable, const std::function<void()>& selectionChanged)
	{
		const QStringList selectedScopes = settings.BuildScopes().split(QRegularExpression("[,;\\n]"), Qt::SkipEmptyParts);

		QVBoxLayout* buildLayout = AddOptionGroup(layout, "Choose products", "Close Launcher before rebuilding its CMake target.");
		auto& rows = AddWorkflowScopeSelection(*buildLayout);
		auto* selectAllBox = AddWorkflowScopeRow(rows, "All", {}, {}, {}, {}, registerFocusable);

		const QVector<QCheckBox*> scopeBoxes{
		    AddWorkflowScopeRow(rows, "Editor", "editor", "Authoring, inspection, and developer tools.", settings.EditorProfile(), selectedScopes, registerFocusable),
		    AddWorkflowScopeRow(rows, "Game", "game", "Standalone Game product.", settings.GameProfile(), selectedScopes, registerFocusable),
		    AddWorkflowScopeRow(rows, "Cooking tools", "cook-tools", "Asset, texture, and shader cooking tools.", settings.EditorProfile(), selectedScopes, registerFocusable)};

		const auto commitSelection = [&settings, scopeBoxes, selectionChanged](bool)
		{
			const QStringList selectedValues = CollectSelectedScopeValues(scopeBoxes);
			settings.SetBuildScopes(selectedValues.join(';'));
			selectionChanged();
		};

		ConnectSelectAllScopeBox(selectAllBox, scopeBoxes, layout.parentWidget(), commitSelection);
		commitSelection(false);
	}
}
