// The Launcher's level browser: shows what each level still needs before it can run and lets the user pick one.

#include "Gui/LauncherLevelCatalog.h"

#include "Gui/LauncherLevelWidgets.h"
#include "Levels/LevelReadiness.h"
#include "Levels/LevelAcquisition.h"

#include "Levels/LevelCatalog.h"

#include <QtGui/QDesktopServices>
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

class LevelCard final : public QWidget
{
public:
	LevelCard(const LauncherLevel& level, QUrl sourceUrl, LevelReadiness readiness, std::uintmax_t downloadBytes, QWidget* parent) :
		QWidget(parent),
		Id(QString::fromStdString(level.Id)),
		Primary(new QPushButton(readiness == LevelReadiness::SyncRequired ? "Sync" : "Open", this)),
		Source(new QPushButton("Source", this)),
		m_title(QString::fromStdString(level.DisplayName.empty() ? level.Id : level.DisplayName)),
		m_description(QString::fromStdString(level.Description)),
		m_art(QStringLiteral(":/SparkleLauncher/Levels/") + Id + "/Thumbnail"),
		m_accent(readiness == LevelReadiness::Ready ? "#76b900" : "#ffb454")
	{
		constexpr const char* statuses[] = {"Ready", "Sync required", "Cook required", "Unavailable"};
		m_status = QString::fromLatin1(statuses[static_cast<std::size_t>(readiness)]);

		const bool bHasDownloadBytes = downloadBytes != 0;
		if (bHasDownloadBytes)
		{
			m_status += QStringLiteral("    %1 MiB download").arg(downloadBytes / (1024.0 * 1024.0), 0, 'f', 1);
		}

		if (m_art.isNull())
		{
			const auto localPreview = level.RecipeDirectory / "Thumbnail.local.jpg";
			m_art.load(QString::fromStdWString(localPreview.wstring()));
		}

		if (m_art.isNull())
		{
			m_art.load(":/SparkleLauncher/Ui/ScenePlaceholder.png");
		}

		Primary->setObjectName("MapCardActionButton");
		Primary->setAccessibleName(Primary->text() + " " + m_title);

		Source->setObjectName("MapCardSourceButton");
		Source->setAccessibleName("Source for " + m_title);
		Source->setVisible(!sourceUrl.isEmpty());
		connect(Source, &QPushButton::clicked, this, [url = std::move(sourceUrl)] { QDesktopServices::openUrl(url); });

		for (QPushButton* button : {Source, Primary})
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
		const auto bodyLeft = body.left();
		Source->setGeometry(bodyLeft, body.bottom() - 27, buttonWidth, 28);
	}

	void mouseReleaseEvent(QMouseEvent* event) override
	{
		const QPoint position = event->position().toPoint();
		const bool bClicked = event->button() == Qt::LeftButton && rect().contains(position);
		if (bClicked)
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
		const auto outline = rect().adjusted(0, 0, -1, -1);
		painter.drawRect(outline);

		const QRect body = BodyRect();
		const QRect heading(body.left(), body.top(), body.width(), 22);
		const auto titleOrigin = heading.topLeft();
		const QRect accent(titleOrigin, QSize(2, 22));
		painter.fillRect(accent, m_accent);

		QFont textFont = font();
		textFont.setPointSizeF(10.5);
		textFont.setBold(true);
		painter.setFont(textFont);
		painter.setPen(QColor("#f4f6f3"));

		const QRect title = heading.adjusted(11, 0, 0, 0);
		const auto titleWidth = title.width();
		const QString elidedTitle = painter.fontMetrics().elidedText(m_title, Qt::ElideRight, titleWidth);
		painter.drawText(title, Qt::AlignVCenter, elidedTitle);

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
	int ArtworkWidth() const noexcept
	{
		const auto artworkWidth = width() * 2 / 5;
		return artworkWidth;
	}

	QRect BodyRect() const
	{
		const int artworkWidth = ArtworkWidth();
		const QRect body = rect().adjusted(artworkWidth, 0, 0, 0);
		const QMargins margins(14, 11, 14, 11);
		auto bodyRect = body.marginsRemoved(margins);
		return bodyRect;
	}

	QString m_title;
	QString m_description;
	QString m_status;
	QPixmap m_art;
	QColor m_accent;
};

class LevelGrid final : public QWidget
{
public:
	using QWidget::QWidget;

	QList<LevelCard*> Cards;

	void LayoutCards()
	{
		constexpr int spacing = 14;
		constexpr int minimumCardWidth = 388;
		constexpr int maximumCardWidth = 620;
		constexpr double cardAspectRatio = 2.42;

		const int count = static_cast<int>(Cards.size());
		const int columns = std::clamp((width() + spacing) / (minimumCardWidth + spacing), 1, std::max(1, count));
		const int cellWidth = std::min(maximumCardWidth, (width() - (columns - 1) * spacing) / columns);
		const auto rowHeight = std::round(cellWidth / cardAspectRatio);
		const int cellHeight = static_cast<int>(rowHeight);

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

LauncherLevelCatalog::LauncherLevelCatalog(const std::filesystem::path& workspace, QWidget* parent) :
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

	const auto card = CreateLevelHeroCard(*verticalScrollBar(), page);
	pageLayout->addWidget(card);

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
	connect(m_reload, &QPushButton::clicked, this, &LauncherLevelCatalog::ReloadRequested);

	m_grid = new LevelGrid(page);
	m_grid->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
	layout->addWidget(m_grid);
	pageLayout->addStretch();
	setWidget(page);
}

static QUrl ResolveSourceUrl(const LauncherLevel& level)
{
	const bool bAssetPacksEmpty = level.AssetPacks.empty();
	if (bAssetPacksEmpty)
	{
		return {};
	}

	const AssetPack& source = level.AssetPacks.front();
	const auto sourceUrlText = QString::fromStdString(source.SourcePageUrl);
	auto sourceUrl = QUrl(sourceUrlText);
	return sourceUrl;
}

void LauncherLevelCatalog::Refresh(const std::filesystem::path& cooked, const std::string& graphicsApi)
{
	const QWidget* focus = QApplication::focusWidget();
	const bool bCardFocused = focus && m_grid->isAncestorOf(focus);
	const QString focusedId = bCardFocused ? focus->property("levelId").toString() : QString();
	const bool bSourceFocused = bCardFocused && focus->objectName() == "MapCardSourceButton";

	qDeleteAll(m_grid->Cards);
	m_grid->Cards.clear();
	QPushButton* restoreFocus = nullptr;

	QString error;
	try
	{
		const bool bSharedContentReady = HasPreparedSharedContent(cooked, graphicsApi);
		const bool bCanSync = CanSyncLevels(m_workspace);

		for (const LauncherLevel& level : ListLauncherLevels(m_workspace))
		{
			const auto status = GetLevelStatus(level, cooked, bSharedContentReady, bCanSync);
			const bool bSync = status.Readiness == LevelReadiness::SyncRequired;
			const QUrl sourceUrl = ResolveSourceUrl(level);

			auto* card = new LevelCard(level, sourceUrl, status.Readiness, status.DownloadBytes, m_grid);
			m_grid->Cards.push_back(card);
			card->show();
			connect(card->Primary, &QPushButton::clicked, this, [this, card, bSync, local = status.bNeedsLocalFiles]() { emit LevelRequested(card->Id, bSync, local); });

			const bool bIdMatches = card->Id == focusedId;
			if (bIdMatches)
			{
				restoreFocus = bSourceFocused && !card->Source->isHidden() ? card->Source : card->Primary;
			}
		}
	}
	catch (const std::exception& failure)
	{
		const char* reason = failure.what();
		error = QString::fromUtf8(reason) + "\nCheck the Launcher level recipes and reload the scene list.";
	}

	m_error->setText(error);
	m_error->setVisible(!error.isEmpty());
	m_reload->setVisible(!error.isEmpty());
	m_grid->LayoutCards();
	SetBusy(m_bBusy);

	const bool bHasRestoreFocus = static_cast<bool>(restoreFocus);
	if (bHasRestoreFocus)
	{
		restoreFocus->setFocus(Qt::OtherFocusReason);
	}
}

void LauncherLevelCatalog::SetBusy(bool bBusy)
{
	m_bBusy = bBusy;
	for (LevelCard* card : m_grid->Cards)
	{
		card->Primary->setEnabled(!bBusy);
	}
}
