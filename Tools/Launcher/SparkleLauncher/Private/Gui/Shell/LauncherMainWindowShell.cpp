#include "Gui/Widgets/LauncherOptionWidgets.h"
#include "Gui/GpuCrash/LauncherGpuCrashPanel.h"
#include "Gui/Shell/LauncherMainWindow.h"
#include "Gui/Pages/Scenes/LauncherSceneCatalog.h"
#include "Gui/Pages/Build/LauncherBuildOptions.h"
#include "Gui/Pages/Clean/LauncherCleanOptions.h"
#include "Gui/Pages/Cook/LauncherCookOptions.h"
#include "Gui/Pages/Workspace/LauncherWorkspaceSetup.h"

#include "ExternalCapture/ExternalCaptureDiscovery.h"
#include "Gui/Models/LauncherOperationRequestFactory.h"
#include "Gui/Widgets/LauncherSelectionWidgets.h"
#include "Gui/App/LauncherSettings.h"
#include "Gui/Style/LauncherUiDesign.h"

#include "SparkleLauncher/BuildWorkspaceOperations.h"
#include "SparkleLauncher/BuildProfileCatalog.h"
#include "Workspace/LauncherProductPaths.h"

#include <QtGui/QColor>
#include <QtWidgets/QButtonGroup>
#include <QtWidgets/QCheckBox>
#include <QtWidgets/QComboBox>
#include <QtWidgets/QFrame>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QLabel>
#include <QtWidgets/QLineEdit>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QScrollArea>
#include <QtWidgets/QSizePolicy>
#include <QtWidgets/QStackedWidget>
#include <QtWidgets/QStyle>
#include <QtWidgets/QToolButton>
#include <QtWidgets/QVBoxLayout>

#include <algorithm>
#include <iterator>

namespace SparkleLauncher
{
	static constexpr int kLauncherIconSize = LauncherUi::Icon::DefaultSize;

	struct LauncherMainWindow::WorkflowPage final
	{
		const char* OperationId;
		const char* Name;
		const char* Action;
		LauncherIcon Icon;
	};

	const LauncherMainWindow::WorkflowPage LauncherMainWindow::Workflows[] = {
	    {SceneWorkflowId, "Quick Start", "Sync All", LauncherIcon::Start},
	    {"workspace.sync-code", "Sync", "Sync All", LauncherIcon::Sync},
	    {"workspace.build", "Build", "Build", LauncherIcon::Build},
	    {"cook.workspace", "Cook", "Cook", LauncherIcon::Cook},
	    {"workspace.clean", "Clean", "Clean", LauncherIcon::Clean},
	};

	static void ApplyFooterContextComboMetrics(QComboBox& combo, int minWidth, int maxWidth)
	{
		combo.setMinimumWidth(minWidth);
		combo.setMaximumWidth(maxWidth);
		combo.setMinimumHeight(LauncherUi::ContextSelector::ComboHeight);
		combo.setMaximumHeight(LauncherUi::ContextSelector::ComboHeight);
	}

	static void PopulateBoundContextCombo(
	    QComboBox* combo,
	    const QVector<LauncherSelectionOption>& options,
	    const QString& currentValue,
	    LauncherSettings& settings,
	    void (LauncherSettings::*setter)(const QString&))
	{
		if (combo == nullptr)
		{
			return;
		}

		const QString effectiveValue = PopulateLauncherSelectionCombo(*combo, options, currentValue);
		if (!effectiveValue.isEmpty() && effectiveValue != currentValue)
		{
			(settings.*setter)(effectiveValue);
		}
	}

	QWidget* LauncherMainWindow::CreateWorkflowSurface(QWidget* parent)
	{
		auto* surface = new QWidget(parent);
		surface->setObjectName("WorkflowSurface");
		auto* surfaceLayout = new QHBoxLayout(surface);
		surfaceLayout->setContentsMargins(0, 0, 0, 0);
		surfaceLayout->setSpacing(0);

		auto* rail = new QFrame(surface);
		rail->setObjectName("ProcessPanel");
		rail->setFixedWidth(LauncherUi::Shell::RailWidth);
		auto* railLayout = new QVBoxLayout(rail);
		railLayout->setContentsMargins(0, LauncherUi::Shell::RailTopPadding, 0, LauncherUi::Shell::RailBottomPadding);
		railLayout->setSpacing(LauncherUi::Shell::RailGroupSpacing);
		m_workflowButtons = new QButtonGroup(rail);
		for (int index = 0; index < static_cast<int>(std::size(Workflows)); ++index)
		{
			const WorkflowPage& workflow = Workflows[index];
			auto* button = new QToolButton(rail);
			button->setText(QString::fromLatin1(workflow.Name));
			button->setObjectName("WorkflowGroupButton");
			button->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
			button->setFixedSize(LauncherUi::Shell::RailWidth, LauncherUi::Shell::RailItemMinHeight);
			button->setAccessibleName(QString::fromLatin1(workflow.Name) + " workflow group");
			button->setIcon(m_icons.Icon(workflow.Icon, QColor(LauncherUi::Color::StateQueued)));
			button->setIconSize(QSize(LauncherUi::Shell::RailIconSize, LauncherUi::Shell::RailIconSize));
			button->setCheckable(true);
			m_workflowButtons->addButton(button, index);
			RegisterFocusable(button);
			railLayout->addWidget(button);
		}
		m_workflowButtons->button(0)->setChecked(true);
		railLayout->addStretch(1);
		connect(m_workflowButtons, &QButtonGroup::buttonClicked, this, &LauncherMainWindow::ShowSelectedWorkflow);

		surfaceLayout->addWidget(rail);
		surfaceLayout->addWidget(CreateOptionsPanel(surface), 1);
		return surface;
	}

	QWidget* LauncherMainWindow::CreateOptionsPanel(QWidget* parent)
	{
		QFrame* panel = new QFrame(parent);
		panel->setObjectName("OptionsPanel");
		QVBoxLayout* layout = new QVBoxLayout(panel);
		layout->setContentsMargins(0, 0, 0, 0);
		layout->setSpacing(0);

		m_optionsStack = new QStackedWidget(panel);
		m_optionsStack->setObjectName("OptionsStack");
		layout->addWidget(m_optionsStack, 1);

		auto* actionPanel = new QFrame(panel);
		actionPanel->setObjectName("ActionMetaPanel");
		auto* actionMetaRowLayout = new QHBoxLayout(actionPanel);
		actionMetaRowLayout->setContentsMargins(LauncherUi::ActionMeta::Margins);
		actionMetaRowLayout->setSpacing(LauncherUi::ActionMeta::Spacing);
		actionMetaRowLayout->addStretch(1);

		m_cleanButton = new QPushButton("Clean", panel);
		m_cleanButton->setObjectName("SecondaryButton");
		m_cleanButton->setFixedSize(LauncherUi::ActionMeta::SecondaryButtonWidth, LauncherUi::ActionMeta::ButtonHeight);
		m_cleanButton->setEnabled(false);
		m_cleanButton->setAccessibleName("Clean selected workflow outputs");
		RegisterFocusable(m_cleanButton);
		connect(m_cleanButton, &QPushButton::clicked, this, &LauncherMainWindow::CleanSelectedOperation);
		actionMetaRowLayout->addWidget(m_cleanButton, 0, Qt::AlignRight | Qt::AlignVCenter);

		m_runButton = new QPushButton("Run", panel);
		m_runButton->setObjectName("PrimaryActionButton");
		m_runButton->setFixedSize(LauncherUi::ActionMeta::PrimaryButtonWidth, LauncherUi::ActionMeta::ButtonHeight);
		m_runButton->setIcon(m_icons.Icon(LauncherIcon::Run, QColor("#071006")));
		m_runButton->setIconSize(QSize(kLauncherIconSize, kLauncherIconSize));
		m_runButton->setEnabled(false);
		m_runButton->setAccessibleName("Run selected workflow");
		RegisterFocusable(m_runButton);
		connect(m_runButton, &QPushButton::clicked, this, &LauncherMainWindow::RunSelectedOperation);
		actionMetaRowLayout->addWidget(m_runButton, 0, Qt::AlignRight | Qt::AlignVCenter);
		layout->addWidget(actionPanel);
		return panel;
	}

	static QVector<LauncherSelectionOption> BuildConfigurationOptions()
	{
		const auto& profiles = GetBuildProfileCatalog();
		QVector<LauncherSelectionOption> options;
		for (const BuildProfile& profile : profiles)
		{
			const QString displayName = QString::fromStdString(ToString(profile.State));
			const QString value = displayName.toLower();
			const auto existing = std::ranges::find(options, value, &LauncherSelectionOption::Value);
			if (existing != options.end())
			{
				continue;
			}

			const auto hasProfile = [&profiles, &profile](BuildProfileTarget target)
			{
				return std::ranges::any_of(profiles, [&profile, target](const BuildProfile& candidate) { return candidate.State == profile.State && candidate.Target == target; });
			};

			QStringList missingProfiles;
			if (!hasProfile(BuildProfileTarget::Editor))
			{
				missingProfiles.push_back("editor");
			}
			if (!hasProfile(BuildProfileTarget::Game))
			{
				missingProfiles.push_back("game");
			}
			const bool bAvailable = missingProfiles.empty();
			options.push_back(
			    {displayName,
			        value,
			        bAvailable ? QStringLiteral("Editor and game profiles can be prepared automatically.") : QStringLiteral("Missing %1 build profile support.").arg(missingProfiles.join(" and ")),
			        bAvailable});
		}
		return options;
	}

	QWidget* LauncherMainWindow::CreateFooterContextPanel(QWidget* parent)
	{
		QFrame* panel = new QFrame(parent);
		panel->setObjectName("FooterContextPanel");
		QHBoxLayout* rowLayout = new QHBoxLayout(panel);
		rowLayout->setContentsMargins(LauncherUi::FooterContext::Margins);
		rowLayout->setSpacing(LauncherUi::FooterContext::ItemSpacing);
		rowLayout->addStretch(1);

		const auto addContextItem = [this, panel, rowLayout](const QString& labelText, QComboBox& combo, int minWidth, int maxWidth)
		{
			QWidget* item = new QWidget(panel);
			item->setObjectName("FooterContextItem");
			QVBoxLayout* itemLayout = new QVBoxLayout(item);
			itemLayout->setContentsMargins(LauncherUi::FooterContext::FieldMargins);
			itemLayout->setSpacing(LauncherUi::FooterContext::FieldSpacing);

			QLabel* label = CreateFieldLabel(labelText);
			label->setObjectName("FooterFieldLabel");
			combo.setObjectName("FooterContextCombo");
			ApplyFooterContextComboMetrics(combo, minWidth, maxWidth);
			label->setBuddy(&combo);
			itemLayout->addWidget(label, 0, Qt::AlignLeft | Qt::AlignBottom);
			itemLayout->addWidget(&combo, 0);
			rowLayout->addWidget(item, 0, Qt::AlignVCenter);
		};

		const auto addGroupDivider = [panel, rowLayout]()
		{
			QFrame* divider = new QFrame(panel);
			divider->setObjectName("FooterContextDivider");
			divider->setFixedSize(1, LauncherUi::FooterContext::DividerHeight);
			rowLayout->addWidget(divider, 0, Qt::AlignVCenter);
		};

		auto* runModeCombo = CreateContextCombo(&LauncherSettings::SetRunMode);
		runModeCombo->setAccessibleName("Run Mode");
		addContextItem("Run Mode", *runModeCombo, LauncherUi::ContextSelector::RunModeComboMinWidth, LauncherUi::ContextSelector::RunModeComboMaxWidth);
		addGroupDivider();

		auto* graphicsApiCombo = CreateContextCombo(&LauncherSettings::SetGraphicsApi);
		graphicsApiCombo->setAccessibleName("Graphics API");
		addContextItem("Graphics API", *graphicsApiCombo, LauncherUi::ContextSelector::GraphicsApiComboMinWidth, LauncherUi::ContextSelector::GraphicsApiComboMaxWidth);

		m_captureProviderCombo = CreateContextCombo(&LauncherSettings::SetCaptureProvider);
		m_captureProviderCombo->setAccessibleName("GPU Capture");
		m_captureProviderCombo->setToolTip("Attach a capture tool when the Editor starts.");
		m_captureProviderCombo->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
		addContextItem("GPU Capture", *m_captureProviderCombo, LauncherUi::ContextSelector::CaptureComboWidth, LauncherUi::ContextSelector::CaptureComboWidth);
		const bool bHasBuildSources = HasBuildSources(m_workspaceRoot);
		auto* gpuCrashPanel = new LauncherGpuCrashPanel(bHasBuildSources, m_settings, panel);
		for (QWidget* widget : gpuCrashPanel->GetFocusableWidgets())
		{
			RegisterFocusable(widget);
		}
		rowLayout->addWidget(gpuCrashPanel, 0, Qt::AlignVCenter);
		addGroupDivider();

		auto* buildConfigurationCombo = CreateContextCombo(&LauncherSettings::SetBuildConfiguration);
		buildConfigurationCombo->setAccessibleName("Build Configuration");
		buildConfigurationCombo->setToolTip("Global editor and game configuration. Only configurations backed by both product profiles are selectable.");
		addContextItem("Configuration", *buildConfigurationCombo, LauncherUi::ContextSelector::ConfigurationComboMinWidth, LauncherUi::ContextSelector::ConfigurationComboMaxWidth);

		PopulateBoundContextCombo(
		    runModeCombo,
		    {{"Editor", "editor", "Open the selected map in the project editor.", true}, {"Game", "game", "Run the selected map in the standalone game.", true}},
		    m_settings.RunMode(),
		    m_settings,
		    &LauncherSettings::SetRunMode);
		PopulateBoundContextCombo(
		    graphicsApiCombo,
		    {{"D3D12", "d3d12", "Device support is checked when the product starts.", true}, {"Vulkan", "vulkan", "Device support is checked when the product starts.", true}},
		    m_settings.GraphicsApi(),
		    m_settings,
		    &LauncherSettings::SetGraphicsApi);
		PopulateBoundContextCombo(buildConfigurationCombo, BuildConfigurationOptions(), m_settings.BuildConfiguration(), m_settings, &LauncherSettings::SetBuildConfiguration);
		return panel;
	}

	QComboBox* LauncherMainWindow::CreateContextCombo(void (LauncherSettings::*setter)(const QString&))
	{
		QComboBox* combo = new QComboBox(this);
		RegisterFocusable(combo);

		connect(
		    combo,
		    &QComboBox::currentIndexChanged,
		    [combo, setter, this]()
		    {
			    const QString value = combo->currentData().toString();
			    if (!value.isEmpty())
			    {
				    (m_settings.*setter)(value);
				    if (setter != &LauncherSettings::SetCaptureProvider)
				    {
					    ScheduleUiRefresh(true);
				    }
			    }
		    });

		return combo;
	}

	void LauncherMainWindow::RefreshCaptureSelector()
	{
		const auto& selectedProfile = m_settings.RunMode() == "editor" ? m_settings.EditorProfile() : m_settings.GameProfile();
		const auto profile = selectedProfile.toStdString();
		const auto api = m_settings.GraphicsApi().toStdString();
		QVector<LauncherSelectionOption> options;
		for (auto provider : ExternalCaptureProviders)
		{
			const auto availability = InspectExternalCaptureProvider(provider, api, profile);
			QString detail = QString::fromStdString(availability.Detail);
			if (provider == ExternalCaptureProvider::NsightGraphics)
			{
				detail.prepend("Experimental SDK. ");
			}
			options.push_back(
			    {QString::fromUtf8(ExternalCaptureProviderDisplayName(provider).data()),
			        QString::fromUtf8(ExternalCaptureProviderToString(provider).data()),
			        detail,
			        availability.Available(),
			        availability.bSupported});
		}

		const auto providerName = ExternalCaptureProviderToString(m_settings.CaptureProvider());
		const QString selectedProvider = QString::fromUtf8(providerName.data());
		PopulateBoundContextCombo(m_captureProviderCombo, options, selectedProvider, m_settings, &LauncherSettings::SetCaptureProvider);
	}

	QWidget* LauncherMainWindow::CreateOptionsPage(const QString& operationId, QWidget* parent)
	{
		QScrollArea* scrollArea = new QScrollArea(parent);
		scrollArea->setObjectName("OptionsScrollArea");
		scrollArea->setProperty("OperationId", operationId);
		scrollArea->setWidgetResizable(true);
		scrollArea->setFrameShape(QFrame::NoFrame);
		scrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

		QWidget* content = new QWidget(scrollArea);
		content->setObjectName("OptionsContent");
		const bool bIsSceneSelection = operationId == SceneWorkflowId;
		scrollArea->setAlignment(bIsSceneSelection ? Qt::AlignTop : (Qt::AlignHCenter | Qt::AlignTop));
		content->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Minimum);
		if (!bIsSceneSelection)
		{
			content->setMaximumWidth(LauncherUi::Page::MaxContentWidth);
		}
		QVBoxLayout* layout = new QVBoxLayout(content);
		layout->setContentsMargins(bIsSceneSelection ? LauncherUi::Page::SceneSelectionMargins : LauncherUi::Page::ContentMargins);
		layout->setSpacing(bIsSceneSelection ? 0 : LauncherUi::Page::Spacing);
		if (bIsSceneSelection)
		{
			m_sceneCatalog->AddSceneSelection(*layout, *scrollArea);
		}
		else
		{
			const auto registerFocusable = [this](QWidget* widget)
			{
				RegisterFocusable(widget);
			};
			if (operationId == "workspace.build")
			{
				BuildLauncherBuildOptions(*layout, m_settings, registerFocusable);
				m_workspaceSetup->AddBuildEnvironmentStatus(*layout, operationId);
			}
			else if (operationId == "cook.workspace")
			{
				BuildLauncherCookOptions(*layout, m_settings, registerFocusable);
				m_workspaceSetup->AddCookEnvironmentStatus(*layout);
			}
			else if (operationId == "workspace.sync-code")
			{
				m_workspaceSetup->AddBuildEnvironmentStatus(*layout, operationId);
			}
			else if (operationId == "workspace.clean")
			{
				BuildLauncherCleanOptions(*layout, m_settings, registerFocusable);
			}
		}
		layout->addStretch(1);
		scrollArea->setWidget(content);
		return scrollArea;
	}

	const LauncherMainWindow::WorkflowPage& LauncherMainWindow::SelectedWorkflow() const
	{
		return Workflows[m_workflowButtons->checkedId()];
	}

	QString LauncherMainWindow::SelectedOperationId() const
	{
		return QString::fromLatin1(SelectedWorkflow().OperationId);
	}

	void LauncherMainWindow::ShowSelectedWorkflow()
	{
		const WorkflowPage& workflow = SelectedWorkflow();
		const QString operationId = QString::fromLatin1(workflow.OperationId);
		const bool bSceneWorkflow = operationId == SceneWorkflowId;
		if (m_runButton != nullptr)
		{
			const bool bDestructive = operationId == "workspace.clean";
			m_runButton->setProperty("ActionTone", bDestructive ? "destructive" : "primary");
			const QColor actionColor(bDestructive ? "#ffffff" : "#071006");
			const auto icon = bSceneWorkflow ? LauncherIcon::Sync : workflow.Icon;
			m_runButton->setIcon(m_icons.Icon(icon, actionColor));
			m_runButton->setText(QString::fromLatin1(workflow.Action));

			m_runButton->setAccessibleName(bSceneWorkflow ? "Sync all available levels" : operationId == "workspace.clean" ? "Clean generated repository state" : "Run selected workflow");

			m_runButton->style()->unpolish(m_runButton);
			m_runButton->style()->polish(m_runButton);
		}
		if (m_cleanButton != nullptr)
		{
			m_cleanButton->setProperty("ActionTone", "destructive");
			m_cleanButton->setText(bSceneWorkflow ? "Clean All" : "Clean");
			m_cleanButton->setAccessibleName(bSceneWorkflow ? "Clean all selected levels" : "Clean selected workflow outputs");
			m_cleanButton->style()->unpolish(m_cleanButton);
			m_cleanButton->style()->polish(m_cleanButton);
		}
		ShowOptionsPage(operationId);

		UpdateRunAvailability();
	}
}
