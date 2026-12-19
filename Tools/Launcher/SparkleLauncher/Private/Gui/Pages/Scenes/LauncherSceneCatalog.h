#pragma once

#include <QtWidgets/QWidget>

#include <filesystem>
#include <string>

class QLabel;
class QPushButton;
class QVBoxLayout;

namespace SparkleLauncher
{
	class SceneGrid;

	class LauncherSceneCatalog final : public QWidget
	{
		Q_OBJECT

	public:
		explicit LauncherSceneCatalog(const std::filesystem::path& workspace, QWidget* parent);
		void Refresh(const std::filesystem::path& cooked, const std::string& graphicsApi);
		void SetBusy(bool bBusy);

	signals:
		void ReloadRequested();
		void LevelRequested(const QString& id, bool bSync);

	private:
		const std::filesystem::path& m_workspace;
		QLabel* m_error;
		QPushButton* m_reload;
		QVBoxLayout* m_layout;
		SceneGrid* m_grid = nullptr;
		bool m_bBusy = false;
	};
}
