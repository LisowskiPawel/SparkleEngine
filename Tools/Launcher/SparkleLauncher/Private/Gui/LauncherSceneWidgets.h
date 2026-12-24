#pragma once

#include <filesystem>

class QPainter;
class QPixmap;
class QRectF;
class QWidget;

namespace SparkleLauncher
{
	void DrawCoverPixmap(QPainter& painter, const QRectF& target, const QPixmap& pixmap);
	QWidget* CreateSceneHeroCard(const std::filesystem::path& workspaceRoot, QWidget* parent);
}
