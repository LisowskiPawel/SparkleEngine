// Artwork presentation for the level browser: the hero banner and cover-fitted images.

#include "Gui/LauncherLevelWidgets.h"

#include <QtGui/QPainter>
#include <QtGui/QResizeEvent>
#include <QtWidgets/QLabel>
#include <QtWidgets/QScrollBar>
#include <QtWidgets/QVBoxLayout>

#include <algorithm>

void DrawCoverPixmap(QPainter& painter, const QRectF& target, const QPixmap& source, double verticalAnchor)
{
	const bool bSkipDraw = source.isNull() || target.isEmpty();
	if (bSkipDraw)
	{
		return;
	}

	const double scale = std::max(target.width() / source.width(), target.height() / source.height());
	const QSizeF cropSize = target.size() / scale;
	const QPointF cropOrigin((source.width() - cropSize.width()) / 2, (source.height() - cropSize.height()) * verticalAnchor);

	painter.save();
	painter.setRenderHint(QPainter::SmoothPixmapTransform, true);
	const QRectF sourceRect = QRectF(cropOrigin, cropSize);
	painter.drawPixmap(target, source, sourceRect);
	painter.restore();
}

class LevelHero final : public QWidget
{
public:
	LevelHero(QScrollBar& scrollBar, QWidget* parent) :
		QWidget(parent),
		m_scrollBar(scrollBar),
		m_artwork(":/SparkleLauncher/Ui/ShowcaseHero.png")
	{
		connect(&scrollBar, &QScrollBar::valueChanged, this, [this] { update(); });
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

		auto* caption = new QLabel("Ferris Wheel at dusk", this);
		caption->setStyleSheet("color: #d5d9d4; font-size: 9pt;");
		layout->addWidget(caption);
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

		// Let the photograph travel slightly slower than the title as the banner scrolls out.
		const double progress = std::min(1.0, static_cast<double>(m_scrollBar.value()) / height());
		DrawCoverPixmap(painter, rect(), m_artwork, 0.5 - 0.3 * progress);

		QLinearGradient copyShade(0, 0, width() * 0.46, 0);
		copyShade.setColorAt(0, QColor(0, 0, 0, 164));
		copyShade.setColorAt(0.5, QColor(0, 0, 0, 106));
		copyShade.setColorAt(1, Qt::transparent);
		painter.fillRect(rect(), copyShade);

		QLinearGradient bottomShade(0, 0, 0, height());
		bottomShade.setColorAt(0.5, QColor(15, 17, 16, 0));
		bottomShade.setColorAt(0.86, QColor(15, 17, 16, 172));
		bottomShade.setColorAt(1, background);
		painter.fillRect(rect(), bottomShade);
	}

private:
	const QScrollBar& m_scrollBar;
	QPixmap m_artwork;
};

QWidget* CreateLevelHeroCard(QScrollBar& scrollBar, QWidget* parent)
{
	return new LevelHero(scrollBar, parent);
}
