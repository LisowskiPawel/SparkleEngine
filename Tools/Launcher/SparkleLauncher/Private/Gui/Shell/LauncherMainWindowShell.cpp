#include "Gui/Widgets/LauncherOptionWidgets.h"
#include "Gui/GpuCrash/LauncherGpuCrashPanel.h"
#include "Gui/Shell/LauncherMainWindow.h"
#include "Gui/Pages/Scenes/LauncherSceneCatalog.h"

#include "ExternalCapture/ExternalCaptureDiscovery.h"
#include "Gui/Widgets/LauncherSelectionWidgets.h"
#include "Gui/App/LauncherSettings.h"
#include "Gui/Style/LauncherUiDesign.h"

#include "SparkleLauncher/BuildProfileCatalog.h"
#include "Workspace/LauncherProductPaths.h"

#include <QtGui/QColor>
#include <QtWidgets/QComboBox>
#include <QtWidgets/QFrame>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QLabel>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QScrollArea>
#include <QtWidgets/QSizePolicy>
#include <QtWidgets/QVBoxLayout>

#include <algorithm>

namespace SparkleLauncher
{
	static constexpr int kLauncherIconSize = LauncherUi::Icon::DefaultSize;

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

	QWidget* LauncherMainWindow::CreateQuickStart(QWidget* parent)
	{
		auto* page = new QWidget(parent);
		auto* layout = new QVBoxLayout(page);
		layout->setContentsMargins(0, 0, 0, 0);
		layout->setSpacing(0);

		auto* scrollArea = new QScrollArea(page);
		scrollArea->setObjectName("OptionsScrollArea");
		scrollArea->setWidgetResizable(true);
		scrollArea->setFrameShape(QFrame::NoFrame);
		scrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
		auto* content = new QWidget(scrollArea);
		content->setObjectName("OptionsContent");
		content->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Minimum);
		auto* sceneLayout = new QVBoxLayout(content);
		sceneLayout->setContentsMargins(0, 0, 0, LauncherUi::Page::BottomMargin);
		sceneLayout->setSpacing(0);
		scrollArea->setWidget(content);
		layout->addWidget(scrollArea, 1);

		auto* actionPanel = new QFrame(page);
		actionPanel->setObjectName("ActionMetaPanel");
		auto* actions = new QHBoxLayout(actionPanel);
		actions->setContentsMargins(LauncherUi::ActionMeta::Margins);
		actions->addStretch(1);
		auto* sync = new QPushButton("Sync All", actionPanel);
		sync->setObjectName("PrimaryActionButton");
		sync->setFixedSize(LauncherUi::ActionMeta::PrimaryButtonWidth, LauncherUi::ActionMeta::ButtonHeight);
		sync->setIcon(m_icons.Icon(LauncherIcon::Sync, QColor("#071006")));
		sync->setIconSize(QSize(kLauncherIconSize, kLauncherIconSize));
		sync->setAccessibleName("Sync all available levels");
		connect(sync, &QPushButton::clicked, m_sceneCatalog, &LauncherSceneCatalog::SyncAllLevels);
		connect(m_sceneCatalog, &LauncherSceneCatalog::SyncAvailabilityChanged, sync, &QPushButton::setEnabled);

		m_sceneCatalog->AddSceneSelection(*sceneLayout, *scrollArea);
		sceneLayout->addStretch(1);
		RegisterFocusable(sync);
		actions->addWidget(sync, 0, Qt::AlignRight | Qt::AlignVCenter);
		layout->addWidget(actionPanel);
		return page;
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
			        bAvailable ? QStringLiteral("Use staged Editor or Game binaries for this configuration.") : QStringLiteral("Missing %1 build profile support.").arg(missingProfiles.join(" and ")),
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


}
