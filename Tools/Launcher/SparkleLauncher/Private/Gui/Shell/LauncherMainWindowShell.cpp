#include "Gui/Shell/LauncherMainWindow.h"

#include "ExternalCapture/ExternalCaptureDiscovery.h"
#include "Gui/GpuCrash/LauncherGpuCrashPanel.h"
#include "Gui/Style/LauncherUiDesign.h"

#include <QtCore/QSignalBlocker>
#include <QtGui/QStandardItemModel>
#include <QtWidgets/QComboBox>
#include <QtWidgets/QFrame>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QLabel>
#include <QtWidgets/QVBoxLayout>

namespace SparkleLauncher
{
	QWidget* LauncherMainWindow::CreateFooter()
	{
		auto* footer = new QFrame(this);
		footer->setObjectName("FooterContextPanel");
		auto* row = new QHBoxLayout(footer);
		row->setContentsMargins(LauncherUi::FooterContext::Margins);
		row->setSpacing(10);
		row->addStretch();
		const auto combo = [this, footer, row](const QString& name, int minWidth, int maxWidth, void (LauncherSettings::*setter)(const QString&))
		{
			auto* field = new QWidget(footer);
			field->setObjectName("FooterContextItem");
			auto* layout = new QVBoxLayout(field);
			layout->setContentsMargins(0, 0, 0, 0);
			layout->setSpacing(0);
			auto* label = new QLabel(name, field);
			label->setObjectName("FooterFieldLabel");
			auto* selector = new QComboBox(field);
			selector->setObjectName("FooterContextCombo");
			selector->setAccessibleName(name);
			selector->setMinimumWidth(minWidth);
			selector->setMaximumWidth(maxWidth);
			selector->setFixedHeight(26);
			label->setBuddy(selector);
			layout->addWidget(label);
			layout->addWidget(selector);
			row->addWidget(field, 0, Qt::AlignVCenter);
			connect(selector, &QComboBox::activated, this, [this, selector, setter](int index) { (m_settings.*setter)(selector->itemData(index).toString()); });
			return selector;
		};
		const auto divider = [row]()
		{
			auto* line = new QFrame();
			line->setObjectName("FooterContextDivider");
			line->setFixedSize(1, 32);
			row->addWidget(line, 0, Qt::AlignVCenter);
		};

		auto* mode = combo("Run Mode", 86, 110, &LauncherSettings::SetRunMode);
		mode->addItem("Editor", "editor");
		mode->addItem("Game", "game");
		divider();
		auto* api = combo("Graphics API", 92, 116, &LauncherSettings::SetGraphicsApi);
		api->addItem("D3D12", "d3d12");
		api->addItem("Vulkan", "vulkan");
		m_capture = combo("GPU Capture", 136, 136, &LauncherSettings::SetCaptureProvider);
		m_capture->setToolTip("Attach a capture tool when the Editor starts.");

		std::error_code error;
		const bool bHasSources = std::filesystem::is_regular_file(m_workspace / "CMakeLists.txt", error);
		auto* crash = new LauncherGpuCrashPanel(bHasSources, m_settings, footer);
		crash->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Preferred);
		row->addWidget(crash, 0, Qt::AlignVCenter);
		divider();
		auto* configuration = combo("Configuration", 140, 180, &LauncherSettings::SetBuildConfiguration);
		configuration->addItem("Development", "development");
		configuration->addItem("Debug", "debug");
		configuration->addItem("Shipping", "shipping");
		return footer;
	}

	void LauncherMainWindow::RefreshCaptureSelector()
	{
		const auto& selectedProfile = m_settings.RunMode() == "editor" ? m_settings.EditorProfile() : m_settings.GameProfile();
		const auto profile = selectedProfile.toStdString();
		const auto api = m_settings.GraphicsApi().toStdString();

		const QSignalBlocker blocker(m_capture);
		m_capture->clear();
		auto* model = static_cast<QStandardItemModel*>(m_capture->model());
		for (auto provider : ExternalCaptureProviders)
		{
			const auto availability = InspectExternalCaptureProvider(provider, api, profile);
			m_capture->addItem(QString::fromUtf8(ExternalCaptureProviderDisplayName(provider)), QString::fromUtf8(ExternalCaptureProviderToString(provider)));
			auto* item = model->item(m_capture->count() - 1);
			item->setEnabled(availability.Available());
			item->setToolTip(QString::fromStdString(availability.Detail));
			item->setAccessibleDescription(item->toolTip());
			if (availability.Available() && provider == m_settings.CaptureProvider())
			{
				m_capture->setCurrentIndex(item->row());
			}
		}

		const auto effectiveProvider = m_capture->currentData().toString();
		if (effectiveProvider.toStdString() != ExternalCaptureProviderToString(m_settings.CaptureProvider()))
		{
			m_settings.SetCaptureProvider(effectiveProvider);
		}
	}
}
