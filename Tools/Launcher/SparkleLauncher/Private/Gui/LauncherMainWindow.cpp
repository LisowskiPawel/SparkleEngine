// The Launcher window: connects the level browser and the run options to syncing and opening a level.

#include "Gui/LauncherMainWindow.h"

#include "Gui/LauncherLevelCatalog.h"
#include "Levels/LevelAcquisition.h"
#include "Levels/LevelLaunch.h"

#include <QtCore/QFile>
#include <QtGui/QIcon>
#include <QtWidgets/QApplication>
#include <QtWidgets/QCheckBox>
#include <QtWidgets/QComboBox>
#include <QtWidgets/QMessageBox>
#include <QtWidgets/QFileDialog>
#include <QtCore/QUrl>
#include <QtWidgets/QVBoxLayout>

#include <utility>

LauncherMainWindow::LauncherMainWindow(std::filesystem::path workspace) :
	m_workspace(std::move(workspace))
{
	setWindowTitle("Sparkle Launcher");
	setObjectName("Launcher");
	setWindowIcon(QIcon(":/SparkleLauncher/Ui/SparkleLauncher.ico"));
	setMinimumSize(1280, 720);
	resize(1480, 860);

	auto* layout = new QVBoxLayout(this);
	layout->setContentsMargins(0, 0, 0, 0);
	layout->setSpacing(0);

	m_catalog = new LauncherLevelCatalog(m_workspace, this);
	layout->addWidget(m_catalog, 1);
	const auto footer = CreateFooter();
	layout->addWidget(footer);

	connect(m_catalog, &LauncherLevelCatalog::ReloadRequested, this, &LauncherMainWindow::RefreshCatalog);
	connect(m_catalog, &LauncherLevelCatalog::LevelRequested, this, &LauncherMainWindow::RequestLevel);
	connect(
		qApp,
		&QApplication::applicationStateChanged,
		this,
		[this](Qt::ApplicationState state)
		{
			const bool bIsApplicationActive = state == Qt::ApplicationActive;
			if (bIsApplicationActive)
			{
				RefreshCatalog();
			}
		});

	QFile style(":/SparkleLauncher/Ui/Launcher.qss");
	const bool bOpen = static_cast<bool>(style.open(QIODevice::ReadOnly));
	if (bOpen)
	{
		const auto styleBytes = style.readAll();
		const auto styleSheet = QString::fromUtf8(styleBytes);
		setStyleSheet(styleSheet);
	}

	RefreshCaptureSelector();
	RefreshCatalog();
}

void LauncherMainWindow::RefreshCatalog()
{
	const bool bIsBusy = m_catalog->IsBusy();
	if (bIsBusy)
	{
		return;
	}

	const bool bCrashDebugging = m_gpuCrashDebugging->isChecked();
	const SparkleTools::ToolOutputPaths outputs = ResolveLevelOutputs(m_workspace, bCrashDebugging);
	const std::filesystem::path cooked = SparkleTools::ShowcaseCookedDirectory(outputs.ProductRoot);
	const std::string graphicsApi = m_graphicsApi->currentData().toString().toStdString();
	m_catalog->Refresh(cooked, graphicsApi);
}

void LauncherMainWindow::RequestLevel(const QString& id, bool bSync, bool bLocalFiles)
{
	const bool bIsBusy = m_catalog->IsBusy();
	if (bIsBusy)
	{
		return;
	}

	std::string localUrl;
	const bool bSyncLocalFiles = bSync && bLocalFiles;
	if (bSyncLocalFiles)
	{
		const auto folder = QFileDialog::getExistingDirectory(this, "Select source files for " + id);
		const bool bFolderEmpty = folder.isEmpty();
		if (bFolderEmpty)
		{
			return;
		}

		localUrl = QUrl::fromLocalFile(folder + "/").toEncoded().toStdString();
	}

	const bool bEditor = m_mode->currentData().toBool();
	const QString role = bEditor ? "Editor" : "Game";
	const QString profile = m_configuration->currentData().toString() + role;

	const auto selectedTool = m_capture->currentData().toInt();
	LevelLaunch level{
		.Workspace = m_workspace,
		.LevelId = id.toStdString(),
		.Profile = profile.toStdString(),
		.GraphicsApi = m_graphicsApi->currentData().toString().toStdString(),
		.Capture = static_cast<ExternalCaptureProvider>(selectedTool),
		.bGpuCrashDebugging = m_gpuCrashDebugging->isChecked()};

	m_catalog->SetBusy(true);
	m_worker = std::jthread(
		[this, level = std::move(level), bSync, localUrl = std::move(localUrl)](std::stop_token stop)
		{
			std::string error;
			try
			{
				if (bSync)
				{
					SyncLevel(level.Workspace, level.LevelId, stop, localUrl);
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

			const bool bStopRequested = stop.stop_requested();
			if (bStopRequested)
			{
				return;
			}

			QMetaObject::invokeMethod(
				this,
				[this, bSync, error = QString::fromStdString(error)]()
				{
					m_catalog->SetBusy(false);
					RefreshCatalog();

					const bool bErrorEmpty = error.isEmpty();
					if (!bErrorEmpty)
					{
						QMessageBox dialog(QMessageBox::Information, bSync ? "Could not sync level" : "Could not open level", error, QMessageBox::Ok, this);
						dialog.setTextFormat(Qt::PlainText);
						dialog.exec();
					}
				},
				Qt::QueuedConnection);
		});
}
