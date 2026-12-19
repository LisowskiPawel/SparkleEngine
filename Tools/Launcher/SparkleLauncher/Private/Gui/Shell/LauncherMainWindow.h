#pragma once

#include <QtWidgets/QMainWindow>

#include <filesystem>
#include <thread>

class QCheckBox;
class QComboBox;

namespace SparkleLauncher
{
	class LauncherSceneCatalog;

	class LauncherMainWindow final : public QMainWindow
	{
	public:
		explicit LauncherMainWindow(std::filesystem::path workspace);
		~LauncherMainWindow() override;

	private:
		QWidget* CreateFooter();
		void RefreshCaptureSelector();
		void RefreshCatalog();
		void RequestLevel(const QString& id, bool bSync);

		std::filesystem::path m_workspace;
		LauncherSceneCatalog* m_catalog = nullptr;
		QComboBox* m_mode = nullptr;
		QComboBox* m_graphicsApi = nullptr;
		QComboBox* m_capture = nullptr;
		QComboBox* m_configuration = nullptr;
		QCheckBox* m_gpuCrashDebugging = nullptr;
		bool m_bBusy = false;
		std::jthread m_worker;
	};
}
