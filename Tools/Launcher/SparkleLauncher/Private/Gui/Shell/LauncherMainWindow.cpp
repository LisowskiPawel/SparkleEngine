#include "Gui/Shell/LauncherMainWindow.h"

#include "Gui/App/LauncherBackend.h"
#include "Gui/App/LauncherSettings.h"
#include "Gui/Pages/Scenes/LauncherSceneCatalog.h"
#include "Gui/Shell/LauncherActivityPanel.h"
#include "Gui/Style/LauncherUiDesign.h"
#include "Gui/Style/LauncherVisualStyle.h"

#include <QtCore/QDateTime>
#include <QtCore/QPointer>
#include <QtCore/QTimer>
#include <QtGui/QGuiApplication>
#include <QtWidgets/QApplication>
#include <QtWidgets/QMessageBox>
#include <QtWidgets/QVBoxLayout>

#include <utility>

namespace SparkleLauncher
{
	static constexpr int kLauncherMinimumWidth = LauncherUi::Window::MinimumWidth;
	static constexpr int kLauncherMinimumHeight = LauncherUi::Window::MinimumHeight;
	static constexpr int kLauncherInitialWidth = LauncherUi::Window::InitialWidth;
	static constexpr int kLauncherInitialHeight = LauncherUi::Window::InitialHeight;
	static constexpr qint64 kActivationRefreshIntervalMs = 1500;

	LauncherMainWindow::LauncherMainWindow(std::filesystem::path workspaceRoot, LauncherSettings& settings, LauncherBackend& backend, QWidget* parent) :
	    QMainWindow(parent),
	    m_workspaceRoot(std::move(workspaceRoot)),
	    m_settings(settings),
	    m_backend(backend)
	{
		setWindowTitle("Sparkle Launcher");
		setMinimumSize(kLauncherMinimumWidth, kLauncherMinimumHeight);
		resize(kLauncherInitialWidth, kLauncherInitialHeight);
		m_icons.Load();
		const QIcon applicationIcon = m_icons.ApplicationIcon();
		QGuiApplication::setWindowIcon(applicationIcon);
		setWindowIcon(applicationIcon);

		QWidget* centralWidget = new QWidget(this);
		QVBoxLayout* rootLayout = new QVBoxLayout(centralWidget);
		rootLayout->setContentsMargins(0, 0, 0, 0);
		rootLayout->setSpacing(0);

		InitializeQuickStart(*centralWidget);
		rootLayout->addWidget(CreateQuickStart(centralWidget), 1);

		rootLayout->addWidget(m_activityPanel, 0);
		rootLayout->addWidget(CreateFooterContextPanel(centralWidget), 0);
		RefreshCaptureSelector();
		setCentralWidget(centralWidget);

		ConfigureTabOrder();
		ApplyLauncherVisualStyle(*this);
		ApplyNativeDarkTitleBar(*this);

		connect(&m_settings, &LauncherSettings::SettingsChanged, this, &LauncherMainWindow::ScheduleUiRefresh);
		connect(&m_backend, &LauncherBackend::OperationStarted, m_activityPanel, &LauncherActivityPanel::DisplayOperationStarted);
		connect(&m_backend, &LauncherBackend::OperationOutputReceived, m_activityPanel, &LauncherActivityPanel::AppendOperationOutput);
		connect(&m_backend, &LauncherBackend::OperationFinished, this, &LauncherMainWindow::DisplayOperationFinished);
		connect(qApp, &QGuiApplication::applicationStateChanged, this, &LauncherMainWindow::HandleApplicationStateChanged);

		QTimer::singleShot(0, this, &LauncherMainWindow::RefreshContent);
	}

	void LauncherMainWindow::InitializeQuickStart(QWidget& parent)
	{
		m_activityPanel = new LauncherActivityPanel(m_icons, [this](QWidget* widget) { RegisterFocusable(widget); }, [this](const QString& runId) { m_backend.CancelOperation(runId); }, &parent);

		m_sceneCatalog = new LauncherSceneCatalog(
		    m_workspaceRoot,
		    m_settings,
		    [this](LauncherOperationInputs request, const QString& title) { return StartOperation(std::move(request), title); },
		    *this);

		connect(m_sceneCatalog, &LauncherSceneCatalog::FocusableWidgetCreated, this, &LauncherMainWindow::RegisterFocusable);
		connect(m_sceneCatalog, &LauncherSceneCatalog::CatalogReloadRequested, this, &LauncherMainWindow::RefreshContent);
	}

	void LauncherMainWindow::HandleApplicationStateChanged(Qt::ApplicationState state)
	{
		if (state != Qt::ApplicationActive)
		{
			return;
		}

		const qint64 nowMs = QDateTime::currentMSecsSinceEpoch();
		if (m_lastActivationRefreshMs != 0 && nowMs - m_lastActivationRefreshMs < kActivationRefreshIntervalMs)
		{
			return;
		}

		m_lastActivationRefreshMs = nowMs;
		ScheduleUiRefresh();
	}

	void LauncherMainWindow::RefreshContent()
	{
		ScheduleUiRefresh();
	}

	void LauncherMainWindow::ScheduleUiRefresh()
	{
		if (m_bUiRefreshQueued)
		{
			return;
		}

		m_bUiRefreshQueued = true;
		QTimer::singleShot(
		    0,
		    this,
		    [this]()
		    {
			    RefreshCaptureSelector();
			    m_sceneCatalog->Refresh();
			    m_bUiRefreshQueued = false;
		    });
	}

	void LauncherMainWindow::RegisterFocusable(QWidget* widget)
	{
		if (widget == nullptr)
		{
			return;
		}

		widget->setFocusPolicy(Qt::StrongFocus);
		m_tabOrderWidgets.removeAll(nullptr);
		m_tabOrderWidgets.push_back(widget);
	}

	void LauncherMainWindow::ConfigureTabOrder()
	{
		QWidget* previousWidget = nullptr;
		for (const QPointer<QWidget>& guardedWidget : m_tabOrderWidgets)
		{
			QWidget* widget = guardedWidget.data();
			if (widget == nullptr)
			{
				continue;
			}

			if (previousWidget != nullptr)
			{
				setTabOrder(previousWidget, widget);
			}
			previousWidget = widget;
		}
	}

	QString LauncherMainWindow::StartOperation(LauncherOperationInputs request, const QString& title)
	{
		const auto runId = QStringLiteral("run-%1").arg(++m_nextRunIndex, 4, 10, QChar('0'));
		m_activityPanel->RegisterRun(runId, title);
		m_backend.RunOperation(runId, std::move(request));
		return runId;
	}

	void LauncherMainWindow::DisplayOperationFinished(const QString& runId, const OperationRecord& result)
	{
		m_activityPanel->DisplayOperationFinished(runId, result);
		m_sceneCatalog->CompleteOperation(runId);
		ScheduleUiRefresh();
		if (result.Id == kLevelRunOperation.Id && result.Failure && result.Status != OperationStatus::Canceled)
		{
			const auto& failure = *result.Failure;
			const auto message = QString::fromStdString(failure.Summary + "\n\n" + failure.ExpectedAction);
			QMessageBox::information(this, "Could not open level", message);
		}
	}
}
