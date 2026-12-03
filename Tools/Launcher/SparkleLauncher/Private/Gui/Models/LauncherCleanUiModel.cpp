#include "Gui/Models/LauncherCleanUiModel.h"

#include "SparkleLauncher/MaintenanceOperations.h"

#include <QtCore/QRegularExpression>
#include <QtCore/QStringList>

#include <algorithm>
#include <optional>
#include <vector>

namespace SparkleLauncher
{
	std::optional<std::vector<CleanScope>> ParseCleanScopeSelection(const QString& scopeSelection)
	{
		const QStringList selectedScopes = scopeSelection.split(QRegularExpression("[,;\\n]"), Qt::SkipEmptyParts);
		if (selectedScopes.empty())
		{
			return std::nullopt;
		}

		std::vector<CleanScope> scopes;
		for (const QString& selectedScope : selectedScopes)
		{
			CleanScope scope = CleanScope::Content;
			if (!TryParseCleanScope(selectedScope.trimmed().toStdString(), scope))
			{
				return std::nullopt;
			}
			scopes.push_back(scope);
		}
		return scopes;
	}

	QString CleanScopeSelectionError(const QString& scopeSelection)
	{
		if (scopeSelection.trimmed().isEmpty())
		{
			return "Select at least one generated-data category to clean.";
		}
		if (!ParseCleanScopeSelection(scopeSelection).has_value())
		{
			return "The saved clean selection is invalid. Select the generated-data categories again.";
		}
		return {};
	}

	bool CleanScopeSelectionRequiresContent(const QString& scopeSelection)
	{
		const std::optional<std::vector<CleanScope>> scopes = ParseCleanScopeSelection(scopeSelection);
		return scopes.has_value() && std::any_of(scopes->begin(), scopes->end(), CleanScopeRequiresContent);
	}
}
