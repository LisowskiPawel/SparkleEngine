#include "Gui/Pages/Scenes/LauncherSceneCatalog.h"
#include "Gui/Pages/Scenes/LauncherSceneView.h"
#include "Gui/Widgets/LauncherSceneWidgets.h"
#include "Gui/Style/LauncherUiDesign.h"
#include "Gui/Widgets/LauncherOptionWidgets.h"
#include <QtWidgets/QPushButton>
#include <QtWidgets/QLabel>

#include "Gui/Shell/LauncherActivityPanel.h"
#include "Gui/Models/LauncherLevelUiModel.h"
#include "Gui/App/LauncherSettings.h"

#include <QtWidgets/QWidget>

#include <QtWidgets/QScrollArea>
#include <QtWidgets/QVBoxLayout>
#include <QtWidgets/QMessageBox>
#include <QtGui/QDesktopServices>
#include <QtCore/QUrl>
#include <algorithm>
#include <utility>

namespace SparkleLauncher
{
	LauncherSceneCatalog::LauncherSceneCatalog(
	    const std::filesystem::path& workspaceRoot,
	    LauncherSettings& settings,
	    LauncherActivityPanel& activityPanel,
	    std::function<QString(LauncherOperationRequest, const QString&)> startOperation,
	    QWidget& dialogParent) :
	    QObject(&dialogParent),
	    m_workspaceRoot(workspaceRoot),
	    m_settings(settings),
	    m_activityPanel(&activityPanel),
	    m_startOperation(std::move(startOperation)),
	    m_dialogParent(dialogParent)
	{
	}

	LauncherSceneCatalog::~LauncherSceneCatalog()
	{
		delete m_view;
	}

	void LauncherSceneCatalog::Refresh()
	{
		m_levelModel.Refresh(m_workspaceRoot, m_settings, m_startingLevelRunId.isEmpty() ? QString() : m_startingLevelId);
		const bool bCanSync = std::ranges::any_of(m_levelModel.Levels(), [](const auto& level) { return level.Id != "Empty" && level.bCanPrepare; });
		emit SyncAvailabilityChanged(bCanSync);
		if (m_catalogMessage != nullptr)
		{
			QString message = m_levelModel.Error();
			if (!message.isEmpty())
			{
				message += "\nRestore or repair Projects/Showcase/Levels.catalog, then reload the scene list.";
			}
			m_catalogMessage->setText(message);
			m_catalogMessage->setVisible(!message.isEmpty());
			m_reloadCatalogButton->setVisible(!message.isEmpty());
		}
	}

	void LauncherSceneCatalog::CompleteOperation(const QString& runId)
	{
		if (runId == m_startingLevelRunId)
		{
			m_startingLevelRunId.clear();
			m_startingLevelId.clear();
		}
	}

	void LauncherSceneCatalog::SyncAllLevels()
	{
		LauncherOperationRequest request{
		    .OperationId = "levels.sync",
		    .Inputs = LevelOperationRequest{.WorkspaceRoot = m_workspaceRoot, .bSelectAvailableLevels = true}};
		m_startOperation(std::move(request), QStringLiteral("Sync Available Levels"));
	}

	void LauncherSceneCatalog::AddSceneSelection(QVBoxLayout& layout, QScrollArea& scrollArea)
	{
		layout.addWidget(CreateSceneHeroCard(m_workspaceRoot, layout.parentWidget()));
		auto* body = new QWidget(layout.parentWidget());
		body->setObjectName("SceneSelectionBody");
		auto* bodyLayout = new QVBoxLayout(body);
		// The view includes a trailing cell gutter; the visible cards retain the original right margin.
		bodyLayout
		    ->setContentsMargins(LauncherUi::Scenes::BodyLeft, LauncherUi::Scenes::BodyTop, LauncherUi::Scenes::BodyRight - LauncherUi::MapCatalog::HorizontalSpacing, LauncherUi::Scenes::BodyBottom);
		bodyLayout->setSpacing(LauncherUi::Scenes::SectionSpacing);
		QVBoxLayout* catalogue = AddOptionGroup(*bodyLayout, "Levels", QString());
		m_catalogMessage = new QLabel(catalogue->parentWidget());
		m_catalogMessage->setObjectName("MutedLabel");
		m_catalogMessage->setWordWrap(true);
		catalogue->addWidget(m_catalogMessage);
		m_reloadCatalogButton = new QPushButton("Reload Catalog", catalogue->parentWidget());
		m_reloadCatalogButton->setObjectName("SecondaryButton");
		m_reloadCatalogButton->setMinimumHeight(LauncherUi::ActionMeta::ButtonHeight);
		connect(m_reloadCatalogButton, &QPushButton::clicked, this, &LauncherSceneCatalog::CatalogReloadRequested);
		catalogue->addWidget(m_reloadCatalogButton, 0, Qt::AlignLeft);
		emit FocusableWidgetCreated(m_reloadCatalogButton);
		Refresh();
		m_view = new LauncherSceneView(m_levelModel, catalogue->parentWidget(), [this](QWidget* widget) { emit FocusableWidgetCreated(widget); });
		catalogue->addWidget(m_view);
		connect(m_view, &LauncherSceneView::ActionRequested, this, &LauncherSceneCatalog::DispatchAction);
		connect(
		    m_view,
		    &LauncherSceneView::CurrentItemChanged,
		    &scrollArea,
		    [this, &scrollArea](const QRect& rect)
		    {
			    const QPoint center = m_view->viewport()->mapTo(scrollArea.widget(), rect.center());
			    scrollArea.ensureVisible(center.x(), center.y(), rect.width() / 2, rect.height() / 2);
		    });
		layout.addWidget(body);
	}

	void LauncherSceneCatalog::DispatchAction(const QString& levelId, LauncherLevelAction action)
	{
		Refresh();
		const auto& levels = m_levelModel.Levels();
		const auto found = std::find_if(levels.begin(), levels.end(), [&levelId](const auto& level) { return level.Id == levelId; });
		if (found == levels.end())
		{
			return;
		}
		// Use the current row only until request construction; no row reference survives dispatch.
		const LauncherLevelUiEntry& level = *found;
		if (action == LauncherLevelAction::Run && !m_startingLevelRunId.isEmpty())
		{
			m_activityPanel->ShowRunOutput(m_startingLevelRunId);
			return;
		}
		if (action == LauncherLevelAction::Source)
		{
			if (!level.SourcePageUrl.isEmpty())
			{
				QDesktopServices::openUrl(QUrl(level.SourcePageUrl));
			}
		}
		else if (action == level.Action && action == LauncherLevelAction::Run)
		{
			LevelRunOperationRequest inputs;
			inputs.WorkspaceRoot = m_workspaceRoot;
			inputs.LevelId = level.Id.toStdString();
			inputs.RunMode = m_settings.RunMode() == "game" ? LevelRunMode::Game : LevelRunMode::Editor;
			inputs.ProductProfile = inputs.RunMode == LevelRunMode::Game ? m_settings.GameProfile().toStdString() : m_settings.EditorProfile().toStdString();
			inputs.GraphicsApi = m_settings.GraphicsApi().toStdString();
			inputs.CaptureProvider = m_settings.CaptureProvider();
			inputs.bEnableGpuCrashDebugging = m_settings.IsGpuCrashDebuggingEnabled();
			if (inputs.bEnableGpuCrashDebugging)
			{
				inputs.ShaderExportPath = m_settings.ShaderExportPath().toStdWString();
			}
			LauncherOperationRequest request{.OperationId = "levels.run", .Inputs = std::move(inputs)};
			const QString titlePrefix = m_settings.RunMode() == QStringLiteral("game") ? QStringLiteral("Run ") : QStringLiteral("Open ");
			m_startingLevelId = level.Id;
			m_startingLevelRunId = m_startOperation(std::move(request), titlePrefix + level.DisplayName);
			if (m_startingLevelRunId.isEmpty())
			{
				m_startingLevelId.clear();
			}
			Refresh();
		}
		else if (action == level.Action && action == LauncherLevelAction::Sync)
		{
			LauncherOperationRequest request{
			    .OperationId = "levels.sync",
			    .Inputs = LevelOperationRequest{.WorkspaceRoot = m_workspaceRoot, .RequestedLevelIds = {level.Id.toStdString()}}};
			m_startOperation(std::move(request), QStringLiteral("Sync %1").arg(level.DisplayName));
		}
		else if (action == level.Action && action == LauncherLevelAction::Details)
		{
			QMessageBox::information(&m_dialogParent, level.DisplayName, level.UnavailableReason);
		}
	}

}
