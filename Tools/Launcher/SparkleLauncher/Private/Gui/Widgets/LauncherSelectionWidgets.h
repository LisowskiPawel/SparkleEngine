#pragma once

#include <QtCore/QString>
#include <QtCore/QVector>

class QComboBox;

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

}
