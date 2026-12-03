#pragma once

#include <QtGui/QPixmap>
#include <QtWidgets/QFrame>

class QPaintEvent;
class QResizeEvent;

namespace SparkleLauncher
{
	class SceneHeroCardWidget final : public QFrame
	{
	public:
		explicit SceneHeroCardWidget(QPixmap source, QWidget* parent = nullptr);

		bool hasHeightForWidth() const override;
		int heightForWidth(int width) const override;
		QSize sizeHint() const override;
		QSize minimumSizeHint() const override;

	protected:
		void paintEvent(QPaintEvent* event) override;
		void resizeEvent(QResizeEvent* event) override;

	private:
		void SyncProportionalHeight();
		void UpdateCopyLayout();
		QRectF HeroSceneRect() const;
		double HeroSceneScale() const;

		QPixmap m_source;
	};

}
