// Artwork presentation for the level browser: the hero banner and cover-fitted images.

#pragma once

class QPainter;
class QPixmap;
class QRectF;
class QWidget;

void DrawCoverPixmap(QPainter& painter, const QRectF& target, const QPixmap& source);
QWidget* CreateLevelHeroCard(QWidget* parent);
