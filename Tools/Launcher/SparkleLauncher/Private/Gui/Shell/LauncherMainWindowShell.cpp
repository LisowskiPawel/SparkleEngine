#include "Gui/Shell/LauncherMainWindow.h"

#include "Gui/Style/LauncherUiDesign.h"

#include "RHI/Public/Diagnostics/ExternalCaptureProvider.h"
#include <QtGui/QStandardItemModel>
#include <QtWidgets/QCheckBox>
#include <QtWidgets/QComboBox>
#include <QtWidgets/QFrame>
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
		const auto combo = [footer, row](const QString& name, int minWidth, int maxWidth)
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
			return selector;
		};
		const auto divider = [row]()
		{
			auto* line = new QFrame();
			line->setObjectName("FooterContextDivider");
			line->setFixedSize(1, 32);
			row->addWidget(line, 0, Qt::AlignVCenter);
		};

		m_mode = combo("Run Mode", 86, 110);
		m_mode->addItem("Editor", true);
		m_mode->addItem("Game", false);
		divider();
		m_graphicsApi = combo("Graphics API", 92, 116);
		m_graphicsApi->addItem("D3D12", "d3d12");
		m_graphicsApi->addItem("Vulkan", "vulkan");
		m_capture = combo("GPU Capture", 136, 136);
		m_capture->setToolTip("Attach an installed GPU capture tool when the Editor starts.");
		for (auto provider : ExternalCaptureProviders)
		{
			m_capture->addItem(QString::fromUtf8(ExternalCaptureProviderDisplayName(provider)), static_cast<int>(provider));
		}

		auto* crash = new QWidget(footer);
		crash->setObjectName("FooterContextItem");
		auto* crashLayout = new QVBoxLayout(crash);
		crashLayout->setContentsMargins(0, 0, 0, 0);
		crashLayout->setSpacing(0);
		auto* crashLabel = new QLabel("GPU Crash Debugging", crash);
		crashLabel->setObjectName("FooterFieldLabel");
		m_gpuCrashDebugging = new QCheckBox("Enabled", crash);
		m_gpuCrashDebugging->setFixedHeight(26);
		m_gpuCrashDebugging->setAccessibleName(crashLabel->text());
		m_gpuCrashDebugging->setToolTip("Launch the diagnostic build with Aftermath and GPU breadcrumbs enabled.");
		crashLabel->setBuddy(m_gpuCrashDebugging);
		crashLayout->addWidget(crashLabel);
		crashLayout->addWidget(m_gpuCrashDebugging);
		row->addWidget(crash, 0, Qt::AlignVCenter);
		divider();
		m_configuration = combo("Configuration", 140, 180);
		m_configuration->addItem("Development", "Development");
		m_configuration->addItem("Debug", "Debug");
		m_configuration->addItem("Shipping", "Shipping");

		connect(m_mode, &QComboBox::activated, this, &LauncherMainWindow::RefreshCaptureSelector);
		connect(m_configuration, &QComboBox::activated, this, &LauncherMainWindow::RefreshCaptureSelector);
		connect(m_graphicsApi, &QComboBox::activated, this, &LauncherMainWindow::RefreshCaptureSelector);
		connect(m_graphicsApi, &QComboBox::activated, this, &LauncherMainWindow::RefreshCatalog);
		connect(m_gpuCrashDebugging, &QCheckBox::toggled, this, &LauncherMainWindow::RefreshCaptureSelector);
		connect(m_gpuCrashDebugging, &QCheckBox::toggled, this, &LauncherMainWindow::RefreshCatalog);
		return footer;
	}

	void LauncherMainWindow::RefreshCaptureSelector()
	{
		const bool bEditor = m_mode->currentData().toBool();
		const bool bDevelopmentEditor = bEditor && m_configuration->currentData().toString() != "Shipping";
		const bool bCaptureAvailable = bDevelopmentEditor && !m_gpuCrashDebugging->isChecked();
		const bool bD3d12 = m_graphicsApi->currentData().toString() == "d3d12";
		auto* model = static_cast<QStandardItemModel*>(m_capture->model());
		for (int index = 0; index < m_capture->count(); ++index)
		{
			const auto provider = static_cast<ExternalCaptureProvider>(m_capture->itemData(index).toInt());
			const bool bApiSupported = bD3d12 || provider == ExternalCaptureProvider::RenderDoc;
			const bool bCaptureSupported = bCaptureAvailable && bApiSupported;
			model->item(index)->setEnabled(provider == ExternalCaptureProvider::None || bCaptureSupported);
		}

		if (!model->item(m_capture->currentIndex())->isEnabled())
		{
			m_capture->setCurrentIndex(0);
		}
	}
}
