// Artwork presentation for the level browser: the hero banner and cover-fitted images.

#include "Gui/LauncherLevelWidgets.h"

#include <QtGui/QPainter>
#include <QtGui/QResizeEvent>
#include <QtWidgets/QLabel>
#include <QtWidgets/QVBoxLayout>

#include <algorithm>
#include <utility>

namespace SparkleLauncher
{
	void DrawCoverPixmap(QPainter& painter, const QRectF& target, const QPixmap& source)
	{
		if (source.isNull() || target.isEmpty())
		{
			return;
		}

		const double scale = std::max(target.width() / source.width(), target.height() / source.height());
		const QSizeF cropSize = target.size() / scale;
		const QPointF cropOrigin((source.width() - cropSize.width()) / 2, (source.height() - cropSize.height()) / 2);
		painter.save();
		painter.setRenderHint(QPainter::SmoothPixmapTransform, true);
		painter.drawPixmap(target, source, QRectF(cropOrigin, cropSize));
		painter.restore();
	}

	class LevelHero final : public QWidget
	{
	public:
		LevelHero(QPixmap artwork, QWidget* parent) :
			QWidget(parent),
			m_artwork(std::move(artwork))
		{
			setMinimumHeight(238);
			auto* layout = new QVBoxLayout(this);
			layout->setContentsMargins(56, 48, 56, 36);
			layout->setSpacing(14);
			auto* title = new QLabel("Explore Sparkle", this);
			title->setStyleSheet("color: white; font-size: 24pt; font-weight: bold;");
			layout->addWidget(title);
			auto* guidance = new QLabel("Choose a scene to open in Editor or Game.", this);
			guidance->setStyleSheet("color: white; font-size: 10.25pt;");
			layout->addWidget(guidance);
			layout->addStretch();
		}

	protected:
		void resizeEvent(QResizeEvent* event) override
		{
			const int heroHeight = std::max(238, qRound(event->size().width() * (320.0 / 1560.0)));
			if (heroHeight != minimumHeight() || heroHeight != maximumHeight())
			{
				setFixedHeight(heroHeight);
			}
		}

		void paintEvent(QPaintEvent*) override
		{
			QPainter painter(this);
			const QColor background("#0f1110");
			painter.fillRect(rect(), background);
			DrawCoverPixmap(painter, rect(), m_artwork);

			const qreal divider = width() * 0.4;
			QLinearGradient copyShade(0, 0, divider, 0);
			copyShade.setColorAt(0, QColor(0, 0, 0, 132));
			copyShade.setColorAt(0.52, QColor(0, 0, 0, 72));
			copyShade.setColorAt(1, Qt::transparent);
			painter.fillRect(QRectF(0, 0, divider, height()), copyShade);
			painter.setPen(QColor(118, 185, 0, 105));
			painter.drawLine(QPointF(divider, 0), QPointF(divider, height()));

			QLinearGradient bottomShade(0, 0, 0, height());
			bottomShade.setColorAt(0.5, QColor(15, 17, 16, 0));
			bottomShade.setColorAt(0.86, QColor(15, 17, 16, 172));
			bottomShade.setColorAt(1, background);
			painter.fillRect(rect(), bottomShade);
		}

	private:
		QPixmap m_artwork;
	};

	QWidget* CreateLevelHeroCard(const std::filesystem::path& workspace, QWidget* parent)
	{
		const std::filesystem::path source = workspace / "Tools/Launcher/SparkleLauncher/Assets/Visuals/showcase-hero.png";
		QPixmap artwork(QString::fromStdWString(source.wstring()));
		if (artwork.isNull())
		{
			artwork.load(QCoreApplication::applicationDirPath() + "/Visuals/showcase-hero.png");
		}
		return new LevelHero(std::move(artwork), parent);
	}
}
