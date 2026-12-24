#include "Gui/Shell/LauncherMainWindow.h"

#include "Gui/Pages/Scenes/LauncherSceneCatalog.h"
#include "Levels/LevelOperations.h"
#include "Levels/LevelRunOperations.h"

#include <QtCore/QFile>
#include <QtGui/QIcon>
#include <QtGui/QPainter>
#include <QtWidgets/QApplication>
#include <QtWidgets/QCheckBox>
#include <QtWidgets/QComboBox>
#include <QtWidgets/QMessageBox>
#include <QtWidgets/QVBoxLayout>

#include <algorithm>
#include <utility>

namespace SparkleLauncher
{
	static QIcon ApplicationIcon()
	{
		QIcon icon;
		for (const int size : {16, 24, 32, 48, 64})
		{
			QPixmap pixmap(size, size);
			pixmap.fill(Qt::transparent);

			QPainter painter(&pixmap);
			painter.setRenderHint(QPainter::Antialiasing, true);
			const QRectF bounds(1.0, 1.0, size - 2.0, size - 2.0);
			const qreal radius = std::max(3.0, size * 0.18);
			painter.setPen(QColor("#3f4d35"));
			painter.setBrush(QColor("#151713"));
			painter.drawRoundedRect(bounds, radius, radius);

			painter.setPen(Qt::NoPen);
			painter.setBrush(QColor("#76b900"));
			painter.drawRoundedRect(QRectF(size * 0.18, size * 0.18, size * 0.64, size * 0.16), radius * 0.45, radius * 0.45);
			painter.setBrush(QColor("#dff3cf"));
			painter.drawEllipse(QRectF(size * 0.62, size * 0.62, size * 0.18, size * 0.18));

			QFont font("Segoe UI");
			font.setBold(true);
			font.setPixelSize(std::max(10, static_cast<int>(size * 0.48)));
			painter.setFont(font);
			painter.setPen(QColor("#f0f3f6"));
			painter.drawText(QRectF(0, size * 0.16, size, size * 0.72), Qt::AlignCenter, "S");
			icon.addPixmap(pixmap);
		}

		return icon;
	}

	LauncherMainWindow::LauncherMainWindow(std::filesystem::path workspace) :
		m_workspace(std::move(workspace))
	{
		setWindowTitle("Sparkle Launcher");
		setObjectName("Launcher");
		setWindowIcon(ApplicationIcon());
		setMinimumSize(1280, 720);
		resize(1480, 860);

		auto* layout = new QVBoxLayout(this);
		layout->setContentsMargins(0, 0, 0, 0);
		layout->setSpacing(0);
		m_catalog = new LauncherSceneCatalog(m_workspace, this);
		layout->addWidget(m_catalog, 1);
		layout->addWidget(CreateFooter());

		connect(m_catalog, &LauncherSceneCatalog::ReloadRequested, this, &LauncherMainWindow::RefreshCatalog);
		connect(m_catalog, &LauncherSceneCatalog::LevelRequested, this, &LauncherMainWindow::RequestLevel);
		connect(
			qApp,
			&QApplication::applicationStateChanged,
			this,
			[this](Qt::ApplicationState state)
			{
				if (state == Qt::ApplicationActive)
				{
					RefreshCatalog();
				}
			});
		QFile style(":/SparkleLauncher/Launcher.qss");
		if (style.open(QIODevice::ReadOnly))
		{
			setStyleSheet(QString::fromUtf8(style.readAll()));
		}

		RefreshCaptureSelector();
		RefreshCatalog();
	}

	void LauncherMainWindow::RefreshCatalog()
	{
		if (m_catalog->IsBusy())
		{
			return;
		}

		const auto outputs = ResolveLevelOutputs(m_workspace, m_gpuCrashDebugging->isChecked());
		const auto cooked = SparkleTools::ShowcaseCookedDirectory(outputs.ProductRoot);
		m_catalog->Refresh(cooked, m_graphicsApi->currentData().toString().toStdString());
	}

	void LauncherMainWindow::RequestLevel(const QString& id, bool bSync)
	{
		if (m_catalog->IsBusy())
		{
			return;
		}

		const bool bEditor = m_mode->currentData().toBool();
		const QString role = bEditor ? "Editor" : "Game";
		const auto profile = m_configuration->currentData().toString() + role;

		LevelLaunch level{
			.Workspace = m_workspace,
			.LevelId = id.toStdString(),
			.Profile = profile.toStdString(),
			.GraphicsApi = m_graphicsApi->currentData().toString().toStdString(),
			.Capture = static_cast<ExternalCaptureProvider>(m_capture->currentData().toInt()),
			.bGpuCrashDebugging = m_gpuCrashDebugging->isChecked()
		};

		m_catalog->SetBusy(true);
		m_worker = std::jthread(
			[this, level = std::move(level), bSync](std::stop_token stop)
			{
				std::string error;
				try
				{
					if (bSync)
					{
						SyncLevel(level.Workspace, level.LevelId, stop);
					}
					else
					{
						OpenLevel(level, stop);
					}
				}
				catch (const std::exception& failure)
				{
					error = failure.what();
				}
				if (stop.stop_requested())
				{
					return;
				}

				QMetaObject::invokeMethod(
					this,
					[this, bSync, error = QString::fromStdString(error)]()
					{
						m_catalog->SetBusy(false);
						RefreshCatalog();
						if (!error.isEmpty())
						{
							QMessageBox dialog(QMessageBox::Information, bSync ? "Could not sync level" : "Could not open level", error, QMessageBox::Ok, this);
							dialog.setTextFormat(Qt::PlainText);
							dialog.exec();
						}
					},
					Qt::QueuedConnection);
			});
	}
}
