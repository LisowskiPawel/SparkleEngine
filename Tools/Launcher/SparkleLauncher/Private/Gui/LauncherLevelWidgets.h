// Artwork presentation for the level browser: the hero banner and cover-fitted images.

#pragma once

#include <filesystem>

class QPainter;
class QPixmap;
class QRectF;
class QWidget;

namespace SparkleLauncher
{
	void DrawCoverPixmap(QPainter& painter, const QRectF& target, const QPixmap& source);
	QWidget* CreateLevelHeroCard(const std::filesystem::path& workspace, QWidget* parent);
}
