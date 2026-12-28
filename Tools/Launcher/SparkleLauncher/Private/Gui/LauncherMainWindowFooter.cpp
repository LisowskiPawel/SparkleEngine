// The Launcher window's run options: which build, graphics API and diagnostics a level opens with.

#include "Gui/LauncherMainWindow.h"

#include "RHI/Public/Diagnostics/ExternalCaptureProvider.h"

#include <QtGui/QStandardItemModel>
#include <QtWidgets/QCheckBox>
#include <QtWidgets/QComboBox>
#include <QtWidgets/QFrame>
#include <QtWidgets/QLabel>
#include <QtWidgets/QVBoxLayout>

static void AddFooterField(QHBoxLayout& row, const QString& name, QWidget* control)
{
	auto* field = new QWidget(row.parentWidget());
	auto* layout = new QVBoxLayout(field);
	layout->setContentsMargins(0, 0, 0, 0);
	layout->setSpacing(0);

	auto* label = new QLabel(name, field);
	label->setObjectName("FooterFieldLabel");
	control->setAccessibleName(name);
	control->setFixedHeight(26);
	label->setBuddy(control);

	layout->addWidget(label);
	layout->addWidget(control);
	row.addWidget(field, 0, Qt::AlignVCenter);
}

static QComboBox* AddFooterSelector(QHBoxLayout& row, const QString& name, int minimumWidth, int maximumWidth)
{
	auto* selector = new QComboBox();
	selector->setObjectName("FooterContextCombo");
	selector->setMinimumWidth(minimumWidth);
	selector->setMaximumWidth(maximumWidth);
	AddFooterField(row, name, selector);
	return selector;
}

static void AddFooterDivider(QHBoxLayout& row)
{
	auto* line = new QFrame();
	line->setObjectName("FooterContextDivider");
	line->setFixedSize(1, 32);
	row.addWidget(line, 0, Qt::AlignVCenter);
}

QWidget* LauncherMainWindow::CreateFooter()
{
	auto* footer = new QFrame(this);
	footer->setObjectName("FooterContextPanel");
	auto* row = new QHBoxLayout(footer);
	row->setContentsMargins(18, 6, 18, 7);
	row->setSpacing(10);
	row->addStretch();

	m_mode = AddFooterSelector(*row, "Run Mode", 86, 110);
	m_mode->addItem("Editor", true);
	m_mode->addItem("Game", false);
	AddFooterDivider(*row);

	m_graphicsApi = AddFooterSelector(*row, "Graphics API", 92, 116);
	m_graphicsApi->addItem("D3D12", "d3d12");
	m_graphicsApi->addItem("Vulkan", "vulkan");

	m_capture = AddFooterSelector(*row, "GPU Capture", 136, 136);
	m_capture->setToolTip("Attach an installed GPU capture tool when the Editor starts.");
	for (const ExternalCaptureTool& tool : ExternalCaptureTools)
	{
		const auto toolLabel = QString::fromUtf8(tool.Label);
		m_capture->addItem(toolLabel, static_cast<int>(tool.Provider));
	}

	m_gpuCrashDebugging = new QCheckBox("Enabled");
	m_gpuCrashDebugging->setToolTip("Launch the diagnostic build with Aftermath and GPU breadcrumbs enabled.");
	AddFooterField(*row, "GPU Crash Debugging", m_gpuCrashDebugging);
	AddFooterDivider(*row);

	m_configuration = AddFooterSelector(*row, "Configuration", 140, 180);
	m_configuration->addItem("Development", "Development");
	m_configuration->addItem("Debug", "Debug");
	m_configuration->addItem("Shipping", "Shipping");

	for (QComboBox* selector : {m_mode, m_configuration, m_graphicsApi})
	{
		connect(selector, &QComboBox::activated, this, &LauncherMainWindow::RefreshCaptureSelector);
	}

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
	const bool bD3D12 = m_graphicsApi->currentData().toString() == "d3d12";

	const auto captureModel = m_capture->model();
	auto* model = static_cast<QStandardItemModel*>(captureModel);
	for (int index = 0; index < m_capture->count(); ++index)
	{
		const auto toolValue = m_capture->itemData(index).toInt();
		const auto provider = static_cast<ExternalCaptureProvider>(toolValue);
		const bool bApiSupported = bD3D12 || provider != ExternalCaptureProvider::Pix;
		const bool bCaptureSupported = bCaptureAvailable && bApiSupported;
		model->item(index)->setEnabled(provider == ExternalCaptureProvider::None || bCaptureSupported);
	}

	const auto selectedIndex = m_capture->currentIndex();
	const bool bItem = model->item(selectedIndex)->isEnabled();
	if (!bItem)
	{
		m_capture->setCurrentIndex(0);
	}
}
