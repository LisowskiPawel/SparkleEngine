#pragma once

class QPainter;
class QPixmap;
class QRectF;

namespace SparkleLauncher
{
	void DrawCoverPixmap(QPainter& painter, const QRectF& target, const QPixmap& source);
}
