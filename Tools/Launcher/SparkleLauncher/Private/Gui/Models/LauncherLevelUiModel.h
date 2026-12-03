#pragma once

#include <QtCore/QAbstractListModel>
#include <QtCore/QVector>
#include <QtGui/QPixmap>

#include <cstdint>
#include <filesystem>

namespace SparkleLauncher
{
	class LauncherSettings;

	enum class LauncherLevelAction : std::uint8_t
	{
		None,
		Run,
		Sync,
		Details,
		Source,
		CopyDetails,
	};

	struct LauncherLevelUiEntry final
	{
		QString Id;
		QString DisplayName;
		QString Description;
		QString ThumbnailPath;
		QString Detail;
		QString Status;
		QString State;
		QString SourcePageUrl;
		QString UnsupportedReason;
		QString ActionText;
		QString ArtworkIdentity;
		QPixmap Artwork;
		LauncherLevelAction Action = LauncherLevelAction::None;
		bool bSelected = false;
		bool bSourceReady = false;
		bool bGameSupported = true;
		bool bReady = false;
		bool bCanSelect = true;
		bool bCanPrepare = false;
		bool bCanSync = false;
	};

	class LauncherLevelUiModel final : public QAbstractListModel
	{
	public:
		using QAbstractListModel::QAbstractListModel;
		void Refresh(const std::filesystem::path& workspaceRoot, const LauncherSettings& settings, const QString& openingLevelId);
		int rowCount(const QModelIndex& parent = QModelIndex()) const override;
		QVariant data(const QModelIndex& index, int role) const override;
		const LauncherLevelUiEntry* Level(const QModelIndex& index) const;

		const QVector<LauncherLevelUiEntry>& Levels() const { return m_levels; }

		const QString& Error() const { return m_error; }

	private:
		QVector<LauncherLevelUiEntry> m_levels;
		QString m_error;
	};
}
