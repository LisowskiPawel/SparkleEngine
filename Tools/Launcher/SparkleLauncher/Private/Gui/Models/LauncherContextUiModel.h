#pragma once

#include <filesystem>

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
		QVector<LauncherSelectionOption> ShaderBackends;
		QVector<LauncherSelectionOption> BuildConfigurations;

		static LauncherContextUiModel Build(const std::filesystem::path& root);
	};
}
