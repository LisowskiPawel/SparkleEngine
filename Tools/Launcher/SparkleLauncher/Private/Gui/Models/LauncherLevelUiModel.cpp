#include "Gui/Models/LauncherLevelUiModel.h"

#include "Gui/App/LauncherSettings.h"
#include "Levels/CookedContentReadiness.h"
#include "Levels/CookedLevelReadiness.h"
#include "Levels/AssetPackSyncPlanner.h"

#include "Core/Public/Diagnostics/Error.h"
#include "ToolOutputPaths.h"
#include "ProjectLevelCatalog.h"

#include <QtGui/QPainter>
#include <QtGui/QLinearGradient>
#include <QtGui/QPen>

#include <algorithm>

#include <filesystem>
#include <string>
#include <system_error>
#include <utility>

namespace SparkleLauncher
{
	static QString FormatArchiveSize(std::uintmax_t byteCount)
	{
		constexpr double bytesPerGibibyte = 1024.0 * 1024.0 * 1024.0;
		constexpr double bytesPerMebibyte = 1024.0 * 1024.0;
		return byteCount >= bytesPerGibibyte ? QString::number(byteCount / bytesPerGibibyte, 'f', 2) + " GiB" : QString::number(byteCount / bytesPerMebibyte, 'f', 2) + " MiB";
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
		LauncherLevelUiEntry entry{
		    .Id = QString::fromStdString(level.id),
		    .DisplayName = QString::fromStdString(level.displayName.empty() ? level.id : level.displayName),
		    .Description = QString::fromStdString(level.description),
		    .SourcePageUrl = QString::fromStdString(level.sourcePageUrl.empty() && assetPack != nullptr ? assetPack->sourcePageUrl : level.sourcePageUrl)};

		if (!level.thumbnailPath.empty())
		{
			entry.Artwork.load(QString::fromStdWString(level.thumbnailPath.wstring()));
		}

		const bool bPrepared = cooked.IsReady() && HasPreparedLevelScene(cookedRoot, level);
		if (bPrepared)
		{
			entry.Status = "Ready";
			entry.State = "ok";
			entry.Action = LauncherLevelAction::Run;
			return entry;
		}

		entry.State = "warning";
		entry.Action = LauncherLevelAction::Details;
		entry.ActionText = level.bSelected ? "Open" : "Details";
		if (!bHasSourceTools)
		{
			entry.Status = "Unavailable";
			entry.UnavailableReason = "This scene needs prepared content. Use a complete Showcase product or the matching source checkout.";
			return entry;
		}

		const auto acquisition = PlanLevelAcquisition(catalog, level);
		if (!acquisition.Blocker.empty())
		{
			entry.Status = "Unavailable";
			entry.UnavailableReason = QString::fromStdString(acquisition.Blocker);
			return entry;
		}

		const bool bNeedsPack = acquisition.Pack != nullptr;
		const bool bNeedsSync = !level.bSelected || bNeedsPack;
		if (level.id != "Empty" && bNeedsSync)
		{
			entry.Status = "Sync required";
			entry.Action = LauncherLevelAction::Sync;
			entry.ActionText = "Sync";
			if (bNeedsPack && acquisition.Pack->archiveBytes != 0)
			{
				entry.Detail = FormatArchiveSize(acquisition.Pack->archiveBytes) + QStringLiteral(" download");
			}
			return entry;
		}

		entry.Status = "Cook required";
		entry.UnavailableReason = "Run Projects/Showcase/CookContent.bat for the selected content, then return to Quick Start.";
		return entry;
	}

	static QVector<LauncherLevelUiEntry> BuildLevels(const std::filesystem::path& workspaceRoot, std::string_view graphicsApi, QString& error)
	{
		const auto showcase = SparkleTools::ShowcaseDirectory(workspaceRoot);
		const auto outputs = SparkleTools::ResolveToolOutputPaths(workspaceRoot);
		const auto cookedRoot = SparkleTools::ShowcaseCookedDirectory(outputs.ProductRoot);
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
			error = QString::fromStdString(loadError.what());
			return {};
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

	void LauncherLevelUiModel::Refresh(const std::filesystem::path& workspaceRoot, const LauncherSettings& settings, const QString& openingLevelId)
	{
		QString error;
		auto levels = BuildLevels(workspaceRoot, settings.GraphicsApi().toStdString(), error);
		for (LauncherLevelUiEntry& level : levels)
		{
			if (level.Artwork.isNull())
			{
				level.Artwork = CreateMapPlaceholder(level);
			}
			if (level.Action == LauncherLevelAction::Run)
			{
				level.ActionText = openingLevelId == level.Id ? QStringLiteral("Opening...") : QStringLiteral("Open");
			}
			if (!openingLevelId.isEmpty())
			{
				level.Action = LauncherLevelAction::None;
			}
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

	const LauncherLevelUiEntry* LauncherLevelUiModel::FindLevel(const QString& levelId) const
	{
		const auto level = std::ranges::find(m_levels, levelId, &LauncherLevelUiEntry::Id);
		return level == m_levels.end() ? nullptr : &*level;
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
