// The Launcher window: connects the level browser and the run options to syncing and opening a level.

#pragma once

#include <QtWidgets/QWidget>

#include <filesystem>
#include <thread>

class QCheckBox;
class QComboBox;

namespace SparkleLauncher
{
	class LauncherLevelCatalog;

	class LauncherMainWindow final : public QWidget
	{
	public:
		explicit LauncherMainWindow(std::filesystem::path workspace);

	private:
		QWidget* CreateFooter();
		void RefreshCaptureSelector();
		void RefreshCatalog();
		void RequestLevel(const QString& id, bool bSync);

		std::filesystem::path m_workspace;
		LauncherLevelCatalog* m_catalog = nullptr;
		QComboBox* m_mode = nullptr;
		QComboBox* m_graphicsApi = nullptr;
		QComboBox* m_capture = nullptr;
		QComboBox* m_configuration = nullptr;
		QCheckBox* m_gpuCrashDebugging = nullptr;
		std::jthread m_worker;
	};
}
