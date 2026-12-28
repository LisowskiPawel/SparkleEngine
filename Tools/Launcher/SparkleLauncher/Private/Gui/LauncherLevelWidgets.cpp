// Artwork presentation for the level browser: the hero banner and cover-fitted images.

#include "Gui/LauncherLevelWidgets.h"

#include <QtGui/QPainter>
#include <QtGui/QResizeEvent>
#include <QtWidgets/QLabel>
#include <QtWidgets/QVBoxLayout>

#include <algorithm>
#include <utility>

void DrawCoverPixmap(QPainter& painter, const QRectF& target, const QPixmap& source)
{
	const bool bSkipDraw = source.isNull() || target.isEmpty();
	if (bSkipDraw)
	{
		return;
	}

	const double scale = std::max(target.width() / source.width(), target.height() / source.height());
	const QSizeF cropSize = target.size() / scale;
	const QPointF cropOrigin((source.width() - cropSize.width()) / 2, (source.height() - cropSize.height()) / 2);

	painter.save();
	painter.setRenderHint(QPainter::SmoothPixmapTransform, true);
	const QRectF sourceRect = QRectF(cropOrigin, cropSize);
	painter.drawPixmap(target, source, sourceRect);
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
		const auto bannerHeight = qRound(event->size().width() * (320.0 / 1560.0));
		const int heroHeight = std::max(238, bannerHeight);
		const bool bUpdateHeight = heroHeight != minimumHeight() || heroHeight != maximumHeight();
		if (bUpdateHeight)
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

		const int panelHeight = height();
		const QRectF shadedArea(0, 0, divider, panelHeight);
		painter.fillRect(shadedArea, copyShade);

		painter.setPen(QColor(118, 185, 0, 105));
		const QPointF dividerTop(divider, 0);
		const QPointF dividerBottom(divider, panelHeight);
		painter.drawLine(dividerTop, dividerBottom);

		QLinearGradient bottomShade(0, 0, 0, height());
		bottomShade.setColorAt(0.5, QColor(15, 17, 16, 0));
		bottomShade.setColorAt(0.86, QColor(15, 17, 16, 172));
		bottomShade.setColorAt(1, background);
		painter.fillRect(rect(), bottomShade);
	}

private:
	QPixmap m_artwork;
};

QWidget* CreateLevelHeroCard(QWidget* parent)
{
	QPixmap artwork(":/SparkleLauncher/Ui/ShowcaseHero.png");
	auto levelHeroCard = new LevelHero(std::move(artwork), parent);
	return levelHeroCard;
}
