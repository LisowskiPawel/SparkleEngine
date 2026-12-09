#pragma once

#include <QtCore/QString>
#include <QtCore/QVector>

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

	struct LauncherContextUiModel final
	{
		QVector<LauncherSelectionOption> RunModes;
		QVector<LauncherSelectionOption> GraphicsApis;
		QVector<LauncherSelectionOption> BuildConfigurations;

		static LauncherContextUiModel Build();
	};
}
