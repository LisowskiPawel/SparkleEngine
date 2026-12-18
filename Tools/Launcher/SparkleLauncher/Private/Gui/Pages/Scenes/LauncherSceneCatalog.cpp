#include "Gui/Pages/Scenes/LauncherSceneCatalog.h"

#include "Gui/Style/LauncherUiDesign.h"
#include "Gui/Widgets/LauncherArtworkWidgets.h"
#include "Levels/AssetPackSyncPlanner.h"
#include "Levels/CookedContentReadiness.h"
#include "Levels/CookedLevelReadiness.h"
#include "Levels/LevelOperations.h"

#include "ProjectLevelCatalog.h"
#include "ToolOutputPaths.h"

#include <QtGui/QDesktopServices>
#include <QtGui/QMouseEvent>
#include <QtGui/QLinearGradient>
#include <QtGui/QPainter>
#include <QtWidgets/QApplication>
#include <QtWidgets/QLabel>
#include <QtWidgets/QMessageBox>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QVBoxLayout>

#include <algorithm>
#include <cmath>

namespace SparkleLauncher
{
	static QPixmap CreateMapPlaceholder(const QString& id)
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

	class SceneCard final : public QWidget
	{
	public:
		SceneCard(const ProjectLevelCatalog& catalog, const ProjectLevelCatalogEntry& level, const QString& status, bool bSync, std::uintmax_t downloadSize, QWidget* parent) :
		    QWidget(parent),
		    Id(QString::fromStdString(level.id)),
		    Primary(new QPushButton(bSync ? "Sync" : "Open", this)),
		    Source(new QPushButton("Source", this)),
		    m_title(QString::fromStdString(level.displayName.empty() ? level.id : level.displayName)),
		    m_description(QString::fromStdString(level.description)),
		    m_status(downloadSize == 0 ? status : status + QStringLiteral("    %1 MiB download").arg(downloadSize / (1024.0 * 1024.0), 0, 'f', 1)),
		    m_art(QString::fromStdWString(level.thumbnailPath.wstring())),
		    m_accent(status == "Ready" ? LauncherUi::Color::Accent : LauncherUi::Color::StateWarning)
		{
			if (m_art.isNull())
			{
				m_art = CreateMapPlaceholder(Id);
			}
			Primary->setObjectName("MapCardActionButton");
			Primary->setAccessibleName(Primary->text() + " " + m_title);
			Source->setObjectName("MapCardSourceButton");
			Source->setAccessibleName("Source for " + m_title);
			const auto pack = catalog.assetPacks.find(level.assetPackId);
			const auto& url = level.sourcePageUrl.empty() && pack != catalog.assetPacks.end() ? pack->second.sourcePageUrl : level.sourcePageUrl;
			Source->setVisible(!url.empty());
			connect(Source, &QPushButton::clicked, this, [url]() { QDesktopServices::openUrl(QUrl(QString::fromStdString(url))); });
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
			const int artWidth = width() * 2 / 5;
			const QRect body = rect().adjusted(artWidth, 0, 0, 0).marginsRemoved(LauncherUi::MapCatalog::CardBodyMargins);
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
			painter.fillRect(rect(), QColor(LauncherUi::Color::Panel));
			const QRect art(0, 0, width() * 2 / 5, height());
			DrawCoverPixmap(painter, art, m_art);
			painter.setPen(underMouse() ? m_accent : QColor(LauncherUi::Color::BorderSoft));
			painter.drawRect(rect().adjusted(0, 0, -1, -1));

			const QRect body = rect().adjusted(art.width(), 0, 0, 0).marginsRemoved(LauncherUi::MapCatalog::CardBodyMargins);
			const QRect heading(body.left(), body.top(), body.width(), 22);
			painter.fillRect(QRect(heading.topLeft(), QSize(2, 22)), m_accent);
			QFont textFont = font();
			textFont.setPointSizeF(10.5);
			textFont.setBold(true);
			painter.setFont(textFont);
			painter.setPen(QColor(LauncherUi::Color::TextPrimary));
			const QRect title = heading.adjusted(11, 0, 0, 0);
			painter.drawText(title, Qt::AlignVCenter, painter.fontMetrics().elidedText(m_title, Qt::ElideRight, title.width()));

			textFont.setBold(false);
			textFont.setPointSizeF(8.75);
			painter.setFont(textFont);
			painter.setPen(QColor(LauncherUi::Color::TextBody));
			const QRect status(body.left(), Primary->y() - 23, body.width(), 16);
			const QRect description(body.left(), heading.bottom() + 7, body.width(), std::max(0, status.top() - heading.bottom() - 14));
			painter.drawText(description, Qt::TextWordWrap | Qt::AlignTop, m_description);
			painter.setPen(m_accent);
			painter.drawText(status, Qt::AlignVCenter, m_status);
		}

	private:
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

	protected:
		void resizeEvent(QResizeEvent*) override
		{
			using namespace LauncherUi::MapCatalog;
			const int count = static_cast<int>(Cards.size());
			const int columns = std::clamp((width() + HorizontalSpacing) / (MinimumCardWidth + HorizontalSpacing), 1, std::max(1, count));
			const int cellWidth = std::min(MaximumCardWidth, (width() - (columns - 1) * HorizontalSpacing) / columns);
			const int cellHeight = static_cast<int>(std::round(cellWidth / CardAspectRatio));
			for (int index = 0; index < count; ++index)
			{
				Cards[index]->setGeometry(index % columns * (cellWidth + HorizontalSpacing), index / columns * (cellHeight + VerticalSpacing), cellWidth, cellHeight);
			}
			const int rows = (count + columns - 1) / columns;
			setFixedHeight(std::max(0, rows * (cellHeight + VerticalSpacing) - VerticalSpacing));
		}
	};

	LauncherSceneCatalog::LauncherSceneCatalog(const std::filesystem::path& workspace, QWidget* parent) :
	    QWidget(parent),
	    m_workspace(workspace),
	    m_error(new QLabel(this)),
	    m_reload(new QPushButton("Reload Catalog", this)),
	    m_layout(new QVBoxLayout(this))
	{
		m_layout->setContentsMargins(36, 32, 36, 6);
		m_layout->setSpacing(4);
		auto* title = new QLabel("Levels", this);
		title->setObjectName("SceneCatalogTitle");
		m_layout->addWidget(title);
		m_error->setObjectName("MutedLabel");
		m_error->setWordWrap(true);
		m_layout->addWidget(m_error);
		m_reload->setObjectName("SecondaryButton");
		m_reload->setMinimumHeight(36);
		m_layout->addWidget(m_reload, 0, Qt::AlignLeft);
		connect(m_reload, &QPushButton::clicked, this, &LauncherSceneCatalog::ReloadRequested);
	}

	void LauncherSceneCatalog::Refresh(const std::string& graphicsApi)
	{
		const auto* focus = QApplication::focusWidget();
		const QString focusedId = focus == nullptr ? QString() : focus->property("levelId").toString();
		const bool bSourceFocused = focus != nullptr && focus->objectName() == "MapCardSourceButton";
		delete m_grid;
		m_grid = new SceneGrid(this);
		m_grid->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
		m_layout->addWidget(m_grid);

		QString error;
		try
		{
			const auto showcase = SparkleTools::ShowcaseDirectory(m_workspace);
			const auto outputs = SparkleTools::ResolveToolOutputPaths(m_workspace);
			const auto cooked = SparkleTools::ShowcaseCookedDirectory(outputs.ProductRoot);
			const auto catalog = LoadProjectLevelCatalog(showcase);
			const bool bCommonReady = InspectCookedContentReadiness(cooked, graphicsApi).IsReady();
			std::error_code fileError;
			const bool bCanSync = std::filesystem::is_regular_file(m_workspace / kAssetSyncScript, fileError);
			for (const auto& level : catalog.levels)
			{
				const bool bReady = bCommonReady && HasPreparedLevelScene(cooked, level);
				const auto acquisition = PlanLevelAcquisition(catalog, level);
				const bool bNeedsAssets = !level.bSelected || acquisition.Pack != nullptr;
				const bool bCanAcquire = bCanSync && acquisition.Blocker.empty();
				const bool bOfferSync = level.id != "Empty" && bNeedsAssets;
				const bool bSync = !bReady && (bOfferSync && bCanAcquire);
				const auto status = bReady ? "Ready" : bSync ? "Sync required" : bCanAcquire ? "Cook required" : "Unavailable";
				const auto downloadSize = bSync && acquisition.Pack != nullptr ? acquisition.Pack->archiveBytes : 0;
				auto* card = new SceneCard(catalog, level, status, bSync, downloadSize, m_grid);
				m_grid->Cards.push_back(card);
				connect(card->Primary, &QPushButton::clicked, this, [this, card, bSync]() { emit LevelRequested(card->Id, bSync); });
				if (card->Id == focusedId)
				{
					(bSourceFocused ? card->Source : card->Primary)->setFocus(Qt::OtherFocusReason);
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
		SetBusy(m_bBusy);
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
