// The Launcher's level browser: shows what each level still needs before it can run and lets the user pick one.

#pragma once

#include <QtWidgets/QScrollArea>

#include <filesystem>
#include <string>

class QLabel;
class QPushButton;

namespace SparkleLauncher
{
	class LevelGrid;

	class LauncherLevelCatalog final : public QScrollArea
	{
		Q_OBJECT

	public:
		explicit LauncherLevelCatalog(const std::filesystem::path& workspace, QWidget* parent);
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
		LevelGrid* m_grid = nullptr;
		bool m_bBusy = false;
	};
}
