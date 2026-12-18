#include "Gui/Pages/Build/LauncherBuildOptions.h"
#include "Gui/Widgets/LauncherOptionWidgets.h"
#include "Gui/Widgets/LauncherSelectionWidgets.h"
#include "Gui/App/LauncherSettings.h"

#include <QtCore/QRegularExpression>
#include <QtCore/QStringList>
#include <QtWidgets/QVBoxLayout>

namespace SparkleLauncher
{
	void BuildLauncherBuildOptions(QVBoxLayout& layout, LauncherSettings& settings, const std::function<void(QWidget*)>& registerFocusable)
	{
		const QStringList selectedScopes = settings.BuildScopes().split(QRegularExpression("[,;\\n]"), Qt::SkipEmptyParts);

		QVBoxLayout* buildLayout = AddOptionGroup(layout, "Choose products", "Close Launcher before rebuilding its CMake target.");
		auto& rows = AddWorkflowScopeSelection(*buildLayout);
		auto* selectAllBox = AddWorkflowScopeRow(rows, "All", {}, {}, {}, {}, registerFocusable);

		const QVector<QCheckBox*> scopeBoxes{
		    AddWorkflowScopeRow(rows, "Editor", "editor", "Authoring, inspection, and developer tools.", settings.EditorProfile(), selectedScopes, registerFocusable),
		    AddWorkflowScopeRow(rows, "Game", "game", "Standalone Game product.", settings.GameProfile(), selectedScopes, registerFocusable),
		    AddWorkflowScopeRow(rows, "Cooking tools", "cook-tools", "Asset, texture, and shader cooking tools.", settings.EditorProfile(), selectedScopes, registerFocusable)};

		BindWorkflowScopeSelection(*selectAllBox, scopeBoxes, [&settings](const QString& value) { settings.SetBuildScopes(value); });
	}
}
