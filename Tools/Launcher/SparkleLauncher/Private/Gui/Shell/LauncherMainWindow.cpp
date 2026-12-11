#include "Gui/Shell/LauncherMainWindow.h"

#include "Gui/App/LauncherBackend.h"
#include "Gui/App/LauncherSettings.h"
#include "Gui/Models/LauncherCleanUiModel.h"
#include "Gui/Models/LauncherOperationRequestFactory.h"
#include "Gui/Pages/Scenes/LauncherSceneCatalog.h"
#include "Gui/Pages/Workspace/LauncherWorkspaceSetup.h"
#include "Gui/Shell/LauncherActivityPanel.h"
#include "Gui/Style/LauncherUiDesign.h"
#include "Gui/Style/LauncherVisualStyle.h"
#include "Gui/Widgets/LauncherActionWidgets.h"

#include "SparkleLauncher/BuildWorkspaceOperations.h"
#include "SparkleLauncher/CookOperations.h"
#include "SparkleLauncher/MaintenanceOperations.h"

#include <QtCore/QDateTime>
#include <QtCore/QPointer>
#include <QtCore/QTimer>
#include <QtGui/QColor>
#include <QtGui/QGuiApplication>
#include <QtWidgets/QAbstractButton>
#include <QtWidgets/QApplication>
#include <QtWidgets/QButtonGroup>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QScrollArea>
#include <QtWidgets/QScrollBar>
#include <QtWidgets/QStackedWidget>
#include <QtWidgets/QStyle>
#include <QtWidgets/QVBoxLayout>

#include <utility>
#include <vector>

namespace SparkleLauncher
{
	static constexpr int kLauncherMinimumWidth = LauncherUi::Window::MinimumWidth;
	static constexpr int kLauncherMinimumHeight = LauncherUi::Window::MinimumHeight;
	static constexpr int kLauncherInitialWidth = LauncherUi::Window::InitialWidth;
	static constexpr int kLauncherInitialHeight = LauncherUi::Window::InitialHeight;
	static constexpr qint64 kActivationRefreshIntervalMs = 1500;

	static void RestoreScrollBarPosition(QScrollBar* scrollBar, int position, QObject* context)
	{
		if (scrollBar == nullptr)
		{
			return;
		}
		QPointer<QScrollBar> guardedScrollBar(scrollBar);

		QTimer::singleShot(
		    0,
		    context,
		    [guardedScrollBar, position]()
		    {
			    if (guardedScrollBar != nullptr)
			    {
				    guardedScrollBar->setValue(position);
			    }
		    });
	}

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

		InitializeWorkflowPresentation(*centralWidget);
		rootLayout->addWidget(CreateWorkflowSurface(centralWidget), 1);

		rootLayout->addWidget(m_activityPanel, 0);
		rootLayout->addWidget(CreateFooterContextPanel(centralWidget), 0);
		RefreshCaptureSelector();
		setCentralWidget(centralWidget);
		ShowSelectedWorkflow();

		ConfigureTabOrder();
		ApplyLauncherVisualStyle(*this);
		ApplyNativeDarkTitleBar(*this);

		connect(&m_settings, &LauncherSettings::SettingsChanged, this, [this]() { ScheduleUiRefresh(false); });
		connect(&m_backend, &LauncherBackend::OperationStarted, m_activityPanel, &LauncherActivityPanel::DisplayOperationStarted);
		connect(&m_backend, &LauncherBackend::OperationOutputReceived, m_activityPanel, &LauncherActivityPanel::AppendOperationOutput);
		connect(&m_backend, &LauncherBackend::OperationFinished, this, &LauncherMainWindow::DisplayOperationFinished);
		connect(qApp, &QGuiApplication::applicationStateChanged, this, &LauncherMainWindow::HandleApplicationStateChanged);

		QTimer::singleShot(0, this, &LauncherMainWindow::RefreshContent);
	}

	void LauncherMainWindow::InitializeWorkflowPresentation(QWidget& parent)
	{
		m_activityPanel = new LauncherActivityPanel(m_icons, [this](QWidget* widget) { RegisterFocusable(widget); }, [this](const QString& runId) { m_backend.CancelOperation(runId); }, &parent);

		m_sceneCatalog = new LauncherSceneCatalog(
		    m_workspaceRoot,
		    m_settings,
		    *m_activityPanel,
		    [this](LauncherOperationRequest request, const QString& title) { return StartOperation(std::move(request), title); },
		    *this);

		m_workspaceSetup = new LauncherWorkspaceSetup(
		    m_workspaceRoot,
		    m_settings,
		    [this](LauncherOperationRequest request, const QString& title) { return StartOperation(std::move(request), title); },
		    *this);

		connect(m_sceneCatalog, &LauncherSceneCatalog::FocusableWidgetCreated, this, &LauncherMainWindow::RegisterFocusable);
		connect(m_sceneCatalog, &LauncherSceneCatalog::CatalogReloadRequested, this, &LauncherMainWindow::RefreshContent);
		connect(m_workspaceSetup, &LauncherWorkspaceSetup::FocusableWidgetCreated, this, &LauncherMainWindow::RegisterFocusable);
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
		ScheduleUiRefresh(true);
	}

	void LauncherMainWindow::RefreshContent()
	{
		ScheduleUiRefresh(true);
	}

	void LauncherMainWindow::ScheduleUiRefresh(bool bRefreshContent)
	{
		m_bRefreshContentRequested = m_bRefreshContentRequested || bRefreshContent;
		if (m_bIsApplyingUiRefresh || m_bUiRefreshQueued)
		{
			return;
		}

		m_bUiRefreshQueued = true;
		QTimer::singleShot(0, this, &LauncherMainWindow::ApplyScheduledUiRefresh);
	}

	void LauncherMainWindow::ApplyScheduledUiRefresh()
	{
		if (m_bIsApplyingUiRefresh)
		{
			return;
		}

		m_bUiRefreshQueued = false;
		const bool bRefreshContent = m_bRefreshContentRequested;
		m_bRefreshContentRequested = false;
		m_bIsApplyingUiRefresh = true;

		if (bRefreshContent)
		{
			RefreshCaptureSelector();
		}

		RebuildOptionsPages();
		UpdateRunAvailability();
		m_bIsApplyingUiRefresh = false;
		if (m_bRefreshContentRequested)
		{
			ScheduleUiRefresh(false);
		}
	}

	void LauncherMainWindow::RebuildOptionsPages()
	{
		if (m_optionsStack == nullptr)
		{
			return;
		}

		int preservedVerticalScroll = 0;
		int preservedHorizontalScroll = 0;
		if (QScrollArea* currentScrollArea = qobject_cast<QScrollArea*>(m_optionsStack->currentWidget()))
		{
			if (QScrollBar* verticalScrollBar = currentScrollArea->verticalScrollBar())
			{
				preservedVerticalScroll = verticalScrollBar->value();
			}
			if (QScrollBar* horizontalScrollBar = currentScrollArea->horizontalScrollBar())
			{
				preservedHorizontalScroll = horizontalScrollBar->value();
			}
		}

		QWidget* scenesPage = FindOptionsPage(SceneWorkflowId);
		while (m_optionsStack->count() > 0)
		{
			QWidget* page = m_optionsStack->widget(0);
			m_optionsStack->removeWidget(page);
			if (page != scenesPage)
			{
				page->deleteLater();
			}
		}
		if (scenesPage != nullptr)
		{
			m_optionsStack->addWidget(scenesPage);
		}
		m_sceneCatalog->Refresh();
		ShowOptionsPage(SelectedOperationId());
		if (auto* scrollArea = qobject_cast<QScrollArea*>(m_optionsStack->currentWidget()))
		{
			RestoreScrollBarPosition(scrollArea->verticalScrollBar(), preservedVerticalScroll, this);
			RestoreScrollBarPosition(scrollArea->horizontalScrollBar(), preservedHorizontalScroll, this);
		}
		ConfigureTabOrder();
	}

	QWidget* LauncherMainWindow::FindOptionsPage(const QString& operationId) const
	{
		for (int index = 0; index < m_optionsStack->count(); ++index)
		{
			auto* page = m_optionsStack->widget(index);
			if (page->property("OperationId").toString() == operationId)
			{
				return page;
			}
		}
		return nullptr;
	}

	void LauncherMainWindow::ShowOptionsPage(const QString& operationId)
	{
		auto* page = FindOptionsPage(operationId);
		if (page == nullptr)
		{
			page = CreateOptionsPage(operationId, m_optionsStack);
			m_optionsStack->addWidget(page);
		}
		m_optionsStack->setCurrentWidget(page);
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

	void LauncherMainWindow::UpdateRunAvailability()
	{
		if (m_runButton == nullptr || m_cleanButton == nullptr)
		{
			return;
		}

		const QString operationId = SelectedOperationId();
		m_runButton->setVisible(true);
		const bool bIsLevelCatalog = operationId == SceneWorkflowId;
		const bool bSupportsActionClean = SupportsActionSpecificClean(operationId.toStdString());
		m_cleanButton->setVisible(bIsLevelCatalog || bSupportsActionClean);
		if (bIsLevelCatalog)
		{
			m_sceneCatalog->UpdateActionAvailability(*m_cleanButton, *m_runButton);
			return;
		}

		std::vector<MaintenanceCleanStep> cleanTargets;
		if (bSupportsActionClean)
		{
			const auto cleanRequest = BuildActionCleanTargetRequest(m_workspaceRoot, m_settings, operationId);
			cleanTargets = BuildActionCleanPaths(cleanRequest);
		}

		const bool bCleanWorkspaceSelected = operationId == "workspace.clean";
		const QString cleanScopeError = bCleanWorkspaceSelected ? CleanScopeSelectionError(m_settings.CleanScope()) : QString();
		if (!cleanScopeError.isEmpty())
		{
			ApplyActionAvailability(*m_runButton, false, cleanScopeError);
			return;
		}

		const bool bCanClean = !cleanTargets.empty();

		ApplyActionAvailability(
		    *m_cleanButton,
		    bCanClean,
		    bCanClean ? "Clean only the generated outputs tied to " + DisplayNameForOperation(operationId) + "." : "Clean is not available for this workflow.");

		UpdateWorkflowRunAvailability(operationId);
	}

	void LauncherMainWindow::UpdateWorkflowRunAvailability(const QString& operationId)
	{
		if (operationId == "workspace.sync-code" && m_workspaceSetup->HasPendingDependencySync())
		{
			ApplyActionAvailability(*m_runButton, false, "Wait for dependency sync to finish.");
			return;
		}

		if (FindBuildWorkspaceOperationDefinition(operationId.toStdString()) != nullptr)
		{
			const BuildWorkspaceOperationRequest request = BuildWorkspacePlanRequest(m_workspaceRoot, m_settings);
			const BuildWorkspaceOperationPlan plan = PlanLauncherOperation(operationId.toStdString(), request);
			ApplyActionAvailability(*m_runButton, plan.bCanRun, {});
			return;
		}

		if (FindCookOperationDefinition(operationId.toStdString()) != nullptr)
		{
			const LauncherOperationRequest operationRequest = BuildLauncherOperationRequest(m_workspaceRoot, m_settings, operationId);
			const auto& cookRequest = std::get<CookOperationRequest>(operationRequest.Inputs);
			const CookOperationPlan plan = PlanLauncherOperation(operationId.toStdString(), cookRequest);
			ApplyActionAvailability(*m_runButton, plan.bCanRun, {});
			return;
		}

		ApplyActionAvailability(*m_runButton, true, {});
	}

}
