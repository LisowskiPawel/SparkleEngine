#pragma once

#include "Gui/App/LauncherSettings.h"

#include <QtWidgets/QMainWindow>

#include <filesystem>
#include <thread>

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
		LauncherSettings m_settings;
		LauncherSceneCatalog* m_catalog = nullptr;
		QComboBox* m_capture = nullptr;
		bool m_bBusy = false;
		std::jthread m_worker;
	};
}
