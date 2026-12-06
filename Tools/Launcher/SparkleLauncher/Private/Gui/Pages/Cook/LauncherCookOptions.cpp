#include "Gui/Pages/Cook/LauncherCookOptions.h"
#include "Gui/Widgets/LauncherOptionWidgets.h"
#include "Gui/Widgets/LauncherSelectionWidgets.h"
#include "Gui/App/LauncherSettings.h"

#include <QtCore/QRegularExpression>
#include <QtCore/QStringList>
#include <QtWidgets/QCheckBox>
#include <QtWidgets/QVBoxLayout>
#include <QtWidgets/QWidget>

namespace SparkleLauncher
{
	void BuildLauncherCookOptions(QVBoxLayout& layout, LauncherSettings& settings, const std::function<void(QWidget*)>& registerFocusable, const std::function<void()>& selectionChanged)
	{
		const QStringList selectedScopes = settings.CookScopes().split(QRegularExpression("[,;\\n]"), Qt::SkipEmptyParts);

		QVBoxLayout* cookLayout = AddOptionGroup(layout, "Choose outputs", {});
		auto& rows = AddWorkflowScopeSelection(*cookLayout);
		auto* selectAllBox = AddWorkflowScopeRow(rows, "All", {}, {}, {}, {}, registerFocusable);

		const QVector<QCheckBox*> scopeBoxes{
		    AddWorkflowScopeRow(rows, "Shaders", "shaders", "Compile every registered shader into the cooked map and code library.", "DXIL + SPIR-V", selectedScopes, registerFocusable),
		    AddWorkflowScopeRow(rows, "Textures", "textures", "Create cooked texture products.", "Asset + Texture cooker", selectedScopes, registerFocusable),
		    AddWorkflowScopeRow(rows, "Scene assets", "assets", "Cook scenes, meshes, and materials.", "Asset cooker", selectedScopes, registerFocusable)};

		QCheckBox* shaderSymbols = new QCheckBox("Generate shader symbols", cookLayout->parentWidget());
		shaderSymbols->setChecked(settings.ShaderSymbols());
		shaderSymbols->setToolTip("Export matched shader code, debug data, and private source.");
		registerFocusable(shaderSymbols);
		cookLayout->addWidget(shaderSymbols);
		QObject::connect(shaderSymbols, &QCheckBox::toggled, &settings, &LauncherSettings::SetShaderSymbols);

		const auto commitSelection = [&settings, scopeBoxes, selectionChanged](bool)
		{
			const QStringList selectedValues = CollectSelectedScopeValues(scopeBoxes);
			settings.SetCookScopes(selectedValues.join(';'));
			selectionChanged();
		};

		ConnectSelectAllScopeBox(selectAllBox, scopeBoxes, layout.parentWidget(), commitSelection);
		commitSelection(false);
	}
}
