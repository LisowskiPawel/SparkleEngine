#pragma once

#include <QtWidgets/QScrollArea>

#include <filesystem>
#include <string>

class QLabel;
class QPushButton;

namespace SparkleLauncher
{
	class SceneGrid;

	class LauncherSceneCatalog final : public QScrollArea
	{
		Q_OBJECT

	public:
		explicit LauncherSceneCatalog(const std::filesystem::path& workspace, QWidget* parent);
		void Refresh(const std::filesystem::path& cooked, const std::string& graphicsApi);
		void SetBusy(bool bBusy);

		bool IsBusy() const noexcept { return m_bBusy; }

	signals:
		void ReloadRequested();
		void LevelRequested(const QString& id, bool bSync);

	private:
		const std::filesystem::path& m_workspace;
		QLabel* m_error = nullptr;
		QPushButton* m_reload = nullptr;
		SceneGrid* m_grid = nullptr;
		bool m_bBusy = false;
	};
}
