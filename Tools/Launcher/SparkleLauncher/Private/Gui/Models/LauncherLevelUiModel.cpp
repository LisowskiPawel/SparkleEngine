#include "Gui/Models/LauncherLevelUiModel.h"

#include "Gui/App/LauncherSettings.h"
#include "Cook/CookedContentReadiness.h"
#include "Levels/CookedLevelReadiness.h"
#include "Levels/AssetPackSyncPlanner.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Paths/FileSystemPaths.h"
#include "Core/Public/Paths/CookedAssetPaths.h"
#include "ToolOutputPaths.h"
#include "ProjectLevelCatalog.h"

#include <QtCore/QFileInfo>
#include <QtGui/QPainter>
#include <QtGui/QLinearGradient>
#include <QtGui/QPen>

#include <algorithm>

#include <filesystem>
#include <string>
#include <system_error>
#include <utility>
#include <vector>

namespace SparkleLauncher
{
	static QString FormatArchiveSize(std::uintmax_t byteCount)
	{
		constexpr double bytesPerGibibyte = 1024.0 * 1024.0 * 1024.0;
		constexpr double bytesPerMebibyte = 1024.0 * 1024.0;
		return byteCount >= bytesPerGibibyte ? QString::number(byteCount / bytesPerGibibyte, 'f', 2) + " GiB" : QString::number(byteCount / bytesPerMebibyte, 'f', 2) + " MiB";
	}

	static QString ResolveLevelStatus(const LauncherLevelUiEntry& level)
	{
		if (!level.UnavailableReason.isEmpty())
		{
			return "Unavailable";
		}
		if (level.bReady)
		{
			return "Ready";
		}
		if (level.bSelected)
		{
			return level.bSourceReady ? QStringLiteral("Cook required") : QStringLiteral("Sync required");
		}
		return level.bSourceReady ? QStringLiteral("Source ready") : QStringLiteral("Available to sync");
	}

	static QString ResolveLevelState(const LauncherLevelUiEntry& level)
	{
		const bool bUnavailable = !level.UnavailableReason.isEmpty();
		const bool bPreparationRequired = level.bSelected && !level.bReady;
		if (bUnavailable || bPreparationRequired)
		{
			return "warning";
		}
		return level.bReady || level.bSourceReady ? QStringLiteral("ok") : QStringLiteral("neutral");
	}

	static LauncherLevelUiEntry BuildCatalogLevel(
	    const ProjectLevelCatalog& catalog,
	    const ProjectLevelCatalogEntry& level,
	    const std::filesystem::path& cookedRoot,
	    const CookedContentReadiness& cooked,
	    bool bHasSourceTools)
	{
		const auto pack = level.assetPackId.empty() ? catalog.assetPacks.end() : catalog.assetPacks.find(level.assetPackId);
		const ProjectAssetPack* assetPack = pack == catalog.assetPacks.end() ? nullptr : &pack->second;
		const auto acquisition = PlanLevelAcquisition(catalog, level);
		const bool bCanAcquire = acquisition.Blocker.empty();
		const bool bNeedsPack = acquisition.Pack != nullptr;
		const bool bCanPrepare = bHasSourceTools && bCanAcquire;
		const auto document = level.id == "Empty" ? std::filesystem::path{} : level.sourcePath;

		LauncherLevelUiEntry entry{
		    .Id = QString::fromStdString(level.id),
		    .DisplayName = QString::fromStdString(level.displayName.empty() ? level.id : level.displayName),
		    .Description = QString::fromStdString(level.description),
		    .ThumbnailPath = QString::fromStdWString(level.thumbnailPath.wstring()),
		    .SourcePageUrl = QString::fromStdString(level.sourcePageUrl.empty() && assetPack != nullptr ? assetPack->sourcePageUrl : level.sourcePageUrl),
		    .bSelected = level.bSelected,
		    .bSourceReady = bCanAcquire && !bNeedsPack,
		    .bReady = cooked.IsReady() && HasPreparedLevelScene(cookedRoot, document),
		    .bCanPrepare = bCanPrepare,
		    .bCanSync = bCanPrepare && bNeedsPack};

		if (!entry.bReady && !entry.bCanPrepare)
		{
			entry.UnavailableReason = bCanAcquire ? QStringLiteral("Prepared content is incomplete. Use a source workspace to cook the scene.") : QString::fromStdString(acquisition.Blocker);
		}
		if (entry.bCanSync && acquisition.Pack->archiveBytes != 0)
		{
			entry.Detail = FormatArchiveSize(acquisition.Pack->archiveBytes) + QStringLiteral(" download");
		}
		return entry;
	}

	static QVector<LauncherLevelUiEntry> BuildRuntimeLevels(const std::filesystem::path& showcase, const std::filesystem::path& cookedRoot, const CookedContentReadiness& cooked, bool bHasSourceTools)
	{
		std::vector<std::filesystem::path> levelIds;
		std::error_code error;
		std::filesystem::directory_iterator entry(showcase / "Levels", error);
		const std::filesystem::directory_iterator end;
		while (!error && entry != end)
		{
			const auto& path = entry->path();
			if (path.extension() == ".level" && entry->is_regular_file(error) && path.stem() != "Empty")
			{
				levelIds.push_back(path.stem());
			}
			if (!error)
			{
				entry.increment(error);
			}
		}
		std::ranges::sort(levelIds);
		levelIds.insert(levelIds.begin(), "Empty");

		QVector<LauncherLevelUiEntry> levels;
		for (const auto& id : levelIds)
		{
			LauncherLevelUiEntry level;
			level.Id = QString::fromStdWString(id.wstring());
			level.DisplayName = level.Id;
			auto thumbnail = showcase / "Launcher" / "Thumbnails" / id;
			thumbnail += ".jpg";
			level.ThumbnailPath = QString::fromStdWString(thumbnail.wstring());
			auto document = showcase / "Levels" / id;
			document += ".level";
			if (id == "Empty")
			{
				document.clear();
			}
			level.bReady = cooked.IsReady() && HasPreparedLevelScene(cookedRoot, document);
			if (!level.bReady)
			{
				level.UnavailableReason = bHasSourceTools ? "Prepared content is incomplete. Repair Levels.catalog, then use Sync and Cook to prepare the scene."
				                                          : "Prepared content is incomplete. Extract a complete Sparkle package and open Launcher from that folder.";
			}
			levels.push_back(std::move(level));
		}
		return levels;
	}

	static QVector<LauncherLevelUiEntry> BuildLevels(const std::filesystem::path& workspaceRoot, std::string_view graphicsApi, QString& error)
	{
		const auto showcase = Filesystem::ShowcaseDirectory(workspaceRoot);
		const auto outputs = SparkleTools::ResolveToolOutputPaths(workspaceRoot);
		const auto cookedRoot = Filesystem::ShowcaseCookedDirectory(outputs.ProductRoot);
		const auto cooked = InspectCookedContentReadiness(cookedRoot, graphicsApi);
		std::error_code sourceError;
		const bool bHasSourceTools = std::filesystem::is_regular_file(workspaceRoot / "Tools/Launcher/SparkleLauncher/Scripts/SyncAssetPack.cmake", sourceError);
		try
		{
			const auto catalog = LoadProjectLevelCatalog(showcase);
			QVector<LauncherLevelUiEntry> levels;
			levels.reserve(static_cast<qsizetype>(catalog.levels.size()));
			for (const ProjectLevelCatalogEntry& level : catalog.levels)
			{
				levels.push_back(BuildCatalogLevel(catalog, level, cookedRoot, cooked, bHasSourceTools));
			}
			return levels;
		}
		catch (const Diagnostics::Error& loadError)
		{
			if (bHasSourceTools)
			{
				error = QString::fromStdString(loadError.what());
			}
			return BuildRuntimeLevels(showcase, cookedRoot, cooked, bHasSourceTools);
		}
	}

	static QPixmap CreateMapPlaceholder(const LauncherLevelUiEntry& level)
	{
		QPixmap placeholder(640, 400);
		if (level.Id == "Empty")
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

		const uint hueSeed = qHash(level.Id);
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

	static QPixmap LoadMapArtwork(const LauncherLevelUiEntry& level)
	{
		if (!level.ThumbnailPath.isEmpty() && QFileInfo::exists(level.ThumbnailPath))
		{
			QPixmap artwork(level.ThumbnailPath);
			if (!artwork.isNull())
			{
				return artwork;
			}
		}
		return CreateMapPlaceholder(level);
	}

	void LauncherLevelUiModel::Refresh(const std::filesystem::path& workspaceRoot, const LauncherSettings& settings, const QString& openingLevelId)
	{
		QString error;
		auto levels = BuildLevels(workspaceRoot, settings.GraphicsApi().toStdString(), error);
		const QString runText = settings.RunMode() == "game" ? QStringLiteral("Run") : QStringLiteral("Open");
		for (LauncherLevelUiEntry& level : levels)
		{
			level.Artwork = LoadMapArtwork(level);
			level.Status = ResolveLevelStatus(level);
			level.State = ResolveLevelState(level);
			const bool bPreparing = !openingLevelId.isEmpty() && openingLevelId == level.Id;
			const bool bSourceMissing = !level.bReady && !level.bSourceReady;
			const bool bSync = bSourceMissing && level.bCanSync;
			const bool bDetails = !level.UnavailableReason.isEmpty();
			level.Action = !openingLevelId.isEmpty() ? LauncherLevelAction::None : bSync ? LauncherLevelAction::Sync : bDetails ? LauncherLevelAction::Details : LauncherLevelAction::Run;
			level.ActionText = bPreparing ? QStringLiteral("Opening...") : bSync ? QStringLiteral("Sync") : bDetails ? QStringLiteral("Details") : runText;
		}
		const bool bSameCount = levels.size() == m_levels.size();
		const bool bSameRows = bSameCount && std::equal(levels.begin(), levels.end(), m_levels.begin(), [](const auto& left, const auto& right) { return left.Id == right.Id; });
		if (!bSameRows)
		{
			beginResetModel();
		}
		m_error = std::move(error);
		m_levels = std::move(levels);
		if (!bSameRows)
		{
			endResetModel();
		}
		else if (!m_levels.empty())
		{
			emit dataChanged(index(0), index(rowCount() - 1));
		}
	}

	int LauncherLevelUiModel::rowCount(const QModelIndex& parent) const
	{
		return parent.isValid() ? 0 : static_cast<int>(m_levels.size());
	}

	const LauncherLevelUiEntry* LauncherLevelUiModel::Level(const QModelIndex& index) const
	{
		const bool bOwnRow = index.model() == this && index.column() == 0;
		const int row = index.row();
		const bool bInRange = row >= 0 && row < m_levels.size();
		return bOwnRow && bInRange ? &m_levels[row] : nullptr;
	}

	QVariant LauncherLevelUiModel::data(const QModelIndex& index, int role) const
	{
		const LauncherLevelUiEntry* level = Level(index);
		if (level == nullptr)
		{
			return {};
		}
		if (role == Qt::DisplayRole || role == Qt::AccessibleTextRole)
		{
			return level->DisplayName;
		}
		if (role == Qt::AccessibleDescriptionRole)
		{
			const auto summary = level->Description + "\n" + level->Status;
			return level->Detail.isEmpty() ? summary : summary + " - " + level->Detail;
		}
		return {};
	}
}
