#pragma once

#include <QtCore/QString>
#include <QtCore/QStringList>
#include <QtCore/QVector>

#include <functional>

class QCheckBox;
class QComboBox;
class QObject;
class QWidget;
class QVBoxLayout;

namespace SparkleLauncher
{
	struct LauncherSelectionOption final
	{
		QString DisplayName;
		QString Value;
		QString Detail;
		bool bAvailable = false;
		bool bSupported = true;
	};

	QString PopulateLauncherSelectionCombo(QComboBox& combo, const QVector<LauncherSelectionOption>& options, const QString& preferredValue);

	void ConnectSelectAllScopeBox(QCheckBox* selectAllBox, const QVector<QCheckBox*>& scopeBoxes, QObject* context, std::function<void(bool)> commitSelection);
	QStringList CollectSelectedScopeValues(const QVector<QCheckBox*>& scopeBoxes);
	QVBoxLayout& AddWorkflowScopeSelection(QVBoxLayout& layout, const QString& accessibleName = {});
	QCheckBox* AddWorkflowScopeRow(
	    QVBoxLayout& layout,
	    const QString& label,
	    const QString& value,
	    const QString& detail,
	    const QString& metadata,
	    const QStringList& selectedScopes,
	    const std::function<void(QWidget*)>& registerFocusable);
}
