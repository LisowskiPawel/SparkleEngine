#include "Gui/Widgets/LauncherSceneWidgets.h"

#include "Gui/Widgets/LauncherLayoutWidgets.h"
#include "Gui/Style/LauncherUiDesign.h"

#include <QtCore/QCoreApplication>
#include <QtGui/QPixmap>
#include <QtWidgets/QFrame>
#include <QtWidgets/QLabel>
#include <QtWidgets/QVBoxLayout>

#include <system_error>

namespace SparkleLauncher
{
	static std::filesystem::path ResolveHeroArtwork(const std::filesystem::path& workspaceRoot)
	{
		const auto source = workspaceRoot / "Tools/Launcher/SparkleLauncher/Assets/Visuals/showcase-hero.png";
		std::error_code error;
		if (std::filesystem::is_regular_file(source, error))
		{
			return source;
		}
		return std::filesystem::path(QCoreApplication::applicationDirPath().toStdWString()) / "Visuals/showcase-hero.png";
	}

	QFrame* CreateSceneHeroCard(const std::filesystem::path& workspaceRoot, QWidget* parent)
	{
		const auto artwork = ResolveHeroArtwork(workspaceRoot);
		const QPixmap heroPixmap(QString::fromStdWString(artwork.wstring()));

		SceneHeroCardWidget* card = new SceneHeroCardWidget(heroPixmap, parent);
		card->setObjectName("CommandHeroCard");
		card->setProperty("State", "neutral");

		auto* layout = new QVBoxLayout(card);
		layout->setSizeConstraint(QLayout::SetNoConstraint);
		layout->setContentsMargins(0, 0, 0, 0);
		layout->setSpacing(LauncherUi::Hero::CopySpacing);

		QLabel* title = new QLabel("Explore Sparkle", card);
		title->setObjectName("CommandHeroTitle");
		layout->addWidget(title);

		QLabel* body = new QLabel("Choose a scene to open in Editor or Game.", card);
		body->setObjectName("CommandHeroText");
		body->setWordWrap(true);
		layout->addWidget(body);

		layout->addStretch(1);

		return card;
	}
}
