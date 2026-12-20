#include "Gui/Pages/Scenes/LauncherSceneCatalog.h"

#include "Gui/Pages/Scenes/LauncherSceneWidgets.h"
#include "Levels/AssetPackSyncPlanner.h"
#include "Levels/CookedContentReadiness.h"
#include "Levels/CookedLevelReadiness.h"
#include "Levels/LevelOperations.h"

#include "ProjectLevelCatalog.h"
#include "ToolOutputPaths.h"

#include <QtGui/QDesktopServices>
#include <QtGui/QLinearGradient>
#include <QtGui/QPainter>
#include <QtGui/QResizeEvent>
#include <QtWidgets/QApplication>
#include <QtWidgets/QLabel>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QVBoxLayout>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <utility>

namespace SparkleLauncher
{
	static QPixmap CreateScenePlaceholder(const QString& id)
	{
		QPixmap placeholder(640, 400);
		if (id == "Empty")
		{
			QPainter painter(&placeholder);
			painter.fillRect(placeholder.rect(), QColor("#101310"));
			painter.setPen(QPen(QColor(118, 185, 45, 45), 1));
			const QPoint horizon(placeholder.width() / 2, placeholder.height() * 2 / 5);
			for (int x = -160; x <= placeholder.width() + 160; x += 64)
			{
				painter.drawLine(horizon, QPoint(x, placeholder.height()));
			}
			for (int y = horizon.y(); y <= placeholder.height(); y += 32)
			{
				painter.drawLine(0, y, placeholder.width(), y);
			}

			painter.setPen(QPen(QColor("#76b92d"), 4));
			const QRect front(placeholder.width() / 2 - 58, placeholder.height() / 2 - 34, 116, 92);
			const QPoint offset(38, -28);
			const QRect back = front.translated(offset);
			painter.drawRect(front);
			painter.drawRect(back);
			painter.drawLine(front.topLeft(), back.topLeft());
			painter.drawLine(front.topRight(), back.topRight());
			painter.drawLine(front.bottomLeft(), back.bottomLeft());
			painter.drawLine(front.bottomRight(), back.bottomRight());
			return placeholder;
		}

		const uint hueSeed = qHash(id);
		const QColor topColor = QColor::fromHsv(static_cast<int>(hueSeed % 80u) + 75, 125, 74);
		const QColor bottomColor = QColor::fromHsv(static_cast<int>((hueSeed + 22u) % 80u) + 75, 175, 24);
		QLinearGradient gradient(0, 0, placeholder.width(), placeholder.height());
		gradient.setColorAt(0.0, topColor);
		gradient.setColorAt(1.0, bottomColor);

		QPainter painter(&placeholder);
		painter.fillRect(placeholder.rect(), gradient);
		painter.setPen(QPen(QColor(255, 255, 255, 28), 3));
		painter.drawLine(0, placeholder.height() * 3 / 4, placeholder.width(), placeholder.height() / 3);
		painter.drawEllipse(QPoint(placeholder.width() * 4 / 5, placeholder.height() / 5), 84, 84);
		painter.setPen(QPen(QColor(232, 242, 224, 115), 5));
		const QRect marker(placeholder.width() / 2 - 54, placeholder.height() / 2 - 44, 108, 88);
		painter.drawRoundedRect(marker, 8, 8);
		painter.drawLine(marker.left() + 18, marker.bottom() - 18, marker.center().x(), marker.top() + 20);
		painter.drawLine(marker.center().x(), marker.top() + 20, marker.right() - 18, marker.bottom() - 18);
		return placeholder;
	}

	enum class SceneReadiness : std::uint8_t
	{
		Ready,
		SyncRequired,
		CookRequired,
		Unavailable
	};

	class SceneCard final : public QWidget
	{
	public:
		SceneCard(const ProjectLevelCatalogEntry& level, QUrl sourceUrl, SceneReadiness readiness, std::uintmax_t downloadBytes, QWidget* parent) :
			QWidget(parent),
			Id(QString::fromStdString(level.id)),
			Primary(new QPushButton(readiness == SceneReadiness::SyncRequired ? "Sync" : "Open", this)),
			Source(new QPushButton("Source", this)),
			m_title(QString::fromStdString(level.displayName.empty() ? level.id : level.displayName)),
			m_description(QString::fromStdString(level.description)),
			m_art(QString::fromStdWString(level.thumbnailPath.wstring())),
			m_accent(readiness == SceneReadiness::Ready ? "#76b900" : "#ffb454")
		{
			constexpr const char* statuses[] = {"Ready", "Sync required", "Cook required", "Unavailable"};
			m_status = QString::fromLatin1(statuses[static_cast<std::size_t>(readiness)]);
			if (downloadBytes != 0)
			{
				m_status += QStringLiteral("    %1 MiB download").arg(downloadBytes / (1024.0 * 1024.0), 0, 'f', 1);
			}
			if (m_art.isNull())
			{
				m_art = CreateScenePlaceholder(Id);
			}
			Primary->setObjectName("MapCardActionButton");
			Primary->setAccessibleName(Primary->text() + " " + m_title);
			Source->setObjectName("MapCardSourceButton");
			Source->setAccessibleName("Source for " + m_title);
			Source->setVisible(!sourceUrl.isEmpty());
			connect(Source, &QPushButton::clicked, this, [url = std::move(sourceUrl)] { QDesktopServices::openUrl(url); });
			for (auto* button : {Source, Primary})
			{
				button->setProperty("levelId", Id);
			}
		}

		const QString Id;
		QPushButton* const Primary;
		QPushButton* const Source;

	protected:
		void resizeEvent(QResizeEvent*) override
		{
			const QRect body = BodyRect();
			const int buttonWidth = std::min(88, (body.width() - 8) / 2);
			Primary->setGeometry(body.right() + 1 - buttonWidth, body.bottom() - 27, buttonWidth, 28);
			Source->setGeometry(body.left(), body.bottom() - 27, buttonWidth, 28);
		}

		void mouseReleaseEvent(QMouseEvent* event) override
		{
			if (event->button() == Qt::LeftButton && rect().contains(event->position().toPoint()))
			{
				Primary->click();
			}
		}

		void paintEvent(QPaintEvent*) override
		{
			QPainter painter(this);
			painter.fillRect(rect(), QColor("#1b1e1c"));
			const QRect art(0, 0, ArtworkWidth(), height());
			DrawCoverPixmap(painter, art, m_art);
			painter.setPen(underMouse() ? m_accent : QColor("#343934"));
			painter.drawRect(rect().adjusted(0, 0, -1, -1));

			const QRect body = BodyRect();
			const QRect heading(body.left(), body.top(), body.width(), 22);
			painter.fillRect(QRect(heading.topLeft(), QSize(2, 22)), m_accent);
			QFont textFont = font();
			textFont.setPointSizeF(10.5);
			textFont.setBold(true);
			painter.setFont(textFont);
			painter.setPen(QColor("#f4f6f3"));
			const QRect title = heading.adjusted(11, 0, 0, 0);
			painter.drawText(title, Qt::AlignVCenter, painter.fontMetrics().elidedText(m_title, Qt::ElideRight, title.width()));

			textFont.setBold(false);
			textFont.setPointSizeF(8.75);
			painter.setFont(textFont);
			painter.setPen(QColor("#d5d9d4"));
			const QRect status(body.left(), Primary->y() - 23, body.width(), 16);
			const QRect description(body.left(), heading.bottom() + 7, body.width(), std::max(0, status.top() - heading.bottom() - 14));
			painter.drawText(description, Qt::TextWordWrap | Qt::AlignTop, m_description);
			painter.setPen(m_accent);
			painter.drawText(status, Qt::AlignVCenter, m_status);
		}

	private:
		int ArtworkWidth() const noexcept { return width() * 2 / 5; }

		QRect BodyRect() const { return rect().adjusted(ArtworkWidth(), 0, 0, 0).marginsRemoved(QMargins(14, 11, 14, 11)); }

		QString m_title;
		QString m_description;
		QString m_status;
		QPixmap m_art;
		QColor m_accent;
	};

	class SceneGrid final : public QWidget
	{
	public:
		using QWidget::QWidget;
		QList<SceneCard*> Cards;

		void LayoutCards()
		{
			constexpr int spacing = 14;
			constexpr int minimumCardWidth = 400;
			constexpr int maximumCardWidth = 620;
			constexpr double cardAspectRatio = 2.42;
			const int count = static_cast<int>(Cards.size());
			const int columns = std::clamp((width() + spacing) / (minimumCardWidth + spacing), 1, std::max(1, count));
			const int cellWidth = std::min(maximumCardWidth, (width() - (columns - 1) * spacing) / columns);
			const int cellHeight = static_cast<int>(std::round(cellWidth / cardAspectRatio));
			for (int index = 0; index < count; ++index)
			{
				Cards[index]->setGeometry(index % columns * (cellWidth + spacing), index / columns * (cellHeight + spacing), cellWidth, cellHeight);
			}
			const int rows = (count + columns - 1) / columns;
			setFixedHeight(std::max(0, rows * (cellHeight + spacing) - spacing));
		}

	protected:
		void resizeEvent(QResizeEvent*) override { LayoutCards(); }
	};

	LauncherSceneCatalog::LauncherSceneCatalog(const std::filesystem::path& workspace, QWidget* parent) :
		QScrollArea(parent),
		m_workspace(workspace)
	{
		setObjectName("SceneCatalogScroll");
		setFrameShape(QFrame::NoFrame);
		setWidgetResizable(true);
		setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

		auto* page = new QWidget();
		page->setObjectName("SceneCatalogPage");
		auto* pageLayout = new QVBoxLayout(page);
		pageLayout->setContentsMargins(0, 0, 0, 32);
		pageLayout->setSpacing(0);
		pageLayout->addWidget(CreateSceneHeroCard(m_workspace, page));

		auto* layout = new QVBoxLayout();
		pageLayout->addLayout(layout);
		layout->setContentsMargins(36, 32, 36, 6);
		layout->setSpacing(4);

		auto* title = new QLabel("Levels", page);
		title->setObjectName("SceneCatalogTitle");
		layout->addWidget(title);

		m_error = new QLabel(page);
		m_error->setObjectName("MutedLabel");
		m_error->setTextFormat(Qt::PlainText);
		m_error->setWordWrap(true);
		m_error->hide();
		layout->addWidget(m_error);

		m_reload = new QPushButton("Reload Catalog", page);
		m_reload->setObjectName("SecondaryButton");
		m_reload->setMinimumHeight(36);
		m_reload->hide();
		layout->addWidget(m_reload, 0, Qt::AlignLeft);
		connect(m_reload, &QPushButton::clicked, this, &LauncherSceneCatalog::ReloadRequested);

		m_grid = new SceneGrid(page);
		m_grid->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
		layout->addWidget(m_grid);
		pageLayout->addStretch();
		setWidget(page);
	}

	static QUrl ResolveSourceUrl(const ProjectLevelCatalog& catalog, const ProjectLevelCatalogEntry& level)
	{
		if (!level.sourcePageUrl.empty())
		{
			return QUrl(QString::fromStdString(level.sourcePageUrl));
		}
		const auto pack = catalog.assetPacks.find(level.assetPackId);
		return pack == catalog.assetPacks.end() ? QUrl() : QUrl(QString::fromStdString(pack->second.sourcePageUrl));
	}

	void LauncherSceneCatalog::Refresh(const std::filesystem::path& cooked, const std::string& graphicsApi)
	{
		const auto* focus = QApplication::focusWidget();
		const bool bCardFocused = focus && m_grid->isAncestorOf(focus);
		const QString focusedId = bCardFocused ? focus->property("levelId").toString() : QString();
		const bool bSourceFocused = bCardFocused && focus->objectName() == "MapCardSourceButton";
		qDeleteAll(m_grid->Cards);
		m_grid->Cards.clear();
		QPushButton* restoreFocus = nullptr;

		QString error;
		try
		{
			const auto showcase = SparkleTools::ShowcaseDirectory(m_workspace);
			const auto catalog = LoadProjectLevelCatalog(showcase);
			const bool bSharedContentReady = HasPreparedSharedContent(cooked, graphicsApi);
			std::error_code fileError;
			const bool bCanSync = std::filesystem::is_regular_file(m_workspace / kAssetSyncScript, fileError);
			for (const auto& level : catalog.levels)
			{
				const bool bReady = bSharedContentReady && HasPreparedLevelScene(cooked, level);
				const auto acquisition = PlanLevelAcquisition(catalog, level);
				const bool bNeedsAssets = !level.bSelected || acquisition.Pack != nullptr;
				const bool bCanAcquire = bCanSync && acquisition.Blocker.empty();
				const bool bOfferSync = level.id != "Empty" && bNeedsAssets;
				const bool bCanOfferSync = bOfferSync && bCanAcquire;
				const bool bSync = !bReady && bCanOfferSync;
				const auto cookState = bCanAcquire ? SceneReadiness::CookRequired : SceneReadiness::Unavailable;
				const auto pendingState = bSync ? SceneReadiness::SyncRequired : cookState;
				const auto readiness = bReady ? SceneReadiness::Ready : pendingState;
				const bool bNeedsDownload = bSync && acquisition.Pack != nullptr;
				const auto downloadBytes = bNeedsDownload ? acquisition.Pack->archiveBytes : 0;
				auto* card = new SceneCard(level, ResolveSourceUrl(catalog, level), readiness, downloadBytes, m_grid);
				m_grid->Cards.push_back(card);
				card->show();
				connect(card->Primary, &QPushButton::clicked, this, [this, card, bSync]() { emit LevelRequested(card->Id, bSync); });
				if (card->Id == focusedId)
				{
					restoreFocus = bSourceFocused && !card->Source->isHidden() ? card->Source : card->Primary;
				}
			}
		}
		catch (const std::exception& failure)
		{
			error = QString::fromUtf8(failure.what()) + "\nRestore or repair Projects/Showcase/Levels.catalog, then reload the scene list.";
		}
		m_error->setText(error);
		m_error->setVisible(!error.isEmpty());
		m_reload->setVisible(!error.isEmpty());
		m_grid->LayoutCards();
		SetBusy(m_bBusy);
		if (restoreFocus)
		{
			restoreFocus->setFocus(Qt::OtherFocusReason);
		}
	}

	void LauncherSceneCatalog::SetBusy(bool bBusy)
	{
		m_bBusy = bBusy;
		for (auto* card : m_grid->Cards)
		{
			card->Primary->setEnabled(!bBusy);
		}
	}
}
