#include "Gui/Shell/LauncherMainWindow.h"

#include "Gui/Pages/Scenes/LauncherSceneCatalog.h"
#include "Gui/Style/LauncherUiDesign.h"
#include "Gui/Style/LauncherVisualStyle.h"
#include "Gui/Widgets/LauncherSceneWidgets.h"
#include "Levels/LevelOperations.h"
#include "Levels/LevelRunOperations.h"

#include <QtGui/QIcon>
#include <QtGui/QPainter>
#include <QtWidgets/QApplication>
#include <QtWidgets/QCheckBox>
#include <QtWidgets/QComboBox>
#include <QtWidgets/QMessageBox>
#include <QtWidgets/QScrollArea>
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
		setWindowIcon(ApplicationIcon());
		setMinimumSize(LauncherUi::Window::MinimumWidth, LauncherUi::Window::MinimumHeight);
		resize(LauncherUi::Window::InitialWidth, LauncherUi::Window::InitialHeight);

		auto* root = new QWidget(this);
		auto* layout = new QVBoxLayout(root);
		layout->setContentsMargins(0, 0, 0, 0);
		layout->setSpacing(0);
		auto* scroll = new QScrollArea(root);
		scroll->setObjectName("OptionsScrollArea");
		scroll->setFrameShape(QFrame::NoFrame);
		scroll->setWidgetResizable(true);
		scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
		auto* content = new QWidget(scroll);
		content->setObjectName("OptionsContent");
		auto* page = new QVBoxLayout(content);
		page->setContentsMargins(0, 0, 0, 32);
		page->setSpacing(0);
		page->addWidget(CreateSceneHeroCard(m_workspace, content));
		m_catalog = new LauncherSceneCatalog(m_workspace, content);
		page->addWidget(m_catalog);
		page->addStretch();
		scroll->setWidget(content);
		layout->addWidget(scroll, 1);
		layout->addWidget(CreateFooter());
		setCentralWidget(root);

		connect(m_catalog, &LauncherSceneCatalog::ReloadRequested, this, &LauncherMainWindow::RefreshCatalog);
		connect(m_catalog, &LauncherSceneCatalog::LevelRequested, this, &LauncherMainWindow::RequestLevel);
		connect(
		    qApp,
		    &QApplication::applicationStateChanged,
		    this,
		    [this](Qt::ApplicationState state)
		    {
			    if (state == Qt::ApplicationActive && !m_bBusy)
			    {
				    RefreshCatalog();
			    }
		    });
		ApplyLauncherVisualStyle(*this);
		ApplyNativeDarkTitleBar(*this);
		RefreshCaptureSelector();
		RefreshCatalog();
	}

	LauncherMainWindow::~LauncherMainWindow() = default;

	void LauncherMainWindow::RefreshCatalog()
	{
		const auto outputs = ResolveLevelOutputs(m_workspace, m_gpuCrashDebugging->isChecked());
		const auto cooked = SparkleTools::ShowcaseCookedDirectory(outputs.ProductRoot);
		m_catalog->Refresh(cooked, m_graphicsApi->currentData().toString().toStdString());
	}

	void LauncherMainWindow::RequestLevel(const QString& id, bool bSync)
	{
		if (m_bBusy)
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
		    .bEditor = bEditor,
		    .bGpuCrashDebugging = m_gpuCrashDebugging->isChecked()};

		m_bBusy = true;
		m_catalog->SetBusy(true);
		m_worker = std::jthread(
		    [this, level = std::move(level), bSync](std::stop_token stop)
		    {
			    std::string error;
			    try
			    {
				    error = bSync ? SyncLevel(level.Workspace, level.LevelId, stop) : OpenLevel(level, stop);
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
				        m_bBusy = false;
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
