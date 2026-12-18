#include "Gui/Widgets/LauncherArtworkWidgets.h"

#include <QtGui/QPainter>
#include <QtGui/QPixmap>

#include <algorithm>

namespace SparkleLauncher
{
	void DrawCoverPixmap(QPainter& painter, const QRectF& target, const QPixmap& source)
	{
		if (source.isNull() || target.isEmpty())
		{
			return;
		}

		const double scale = std::max(target.width() / source.width(), target.height() / source.height());
		const QSizeF cropSize = target.size() / scale;
		const QPointF cropOrigin((source.width() - cropSize.width()) / 2, (source.height() - cropSize.height()) / 2);
		painter.save();
		painter.setRenderHint(QPainter::SmoothPixmapTransform, true);
		painter.drawPixmap(target, source, QRectF(cropOrigin, cropSize));
		painter.restore();
	}
}
