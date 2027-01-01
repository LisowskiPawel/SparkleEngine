// Artwork presentation for the level browser: the hero banner and cover-fitted images.

#pragma once

class QPainter;
class QPixmap;
class QRectF;
class QScrollBar;
class QWidget;

void DrawCoverPixmap(QPainter& painter, const QRectF& target, const QPixmap& source, double verticalAnchor = 0.5);
QWidget* CreateLevelHeroCard(QScrollBar& scrollBar, QWidget* parent);
