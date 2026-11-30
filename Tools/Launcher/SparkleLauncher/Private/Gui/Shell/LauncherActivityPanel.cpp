#include "Gui/Shell/LauncherActivityPanel.h"

#include "Gui/Style/LauncherIconLibrary.h"
#include "Gui/Style/LauncherUiDesign.h"

#include <QtGui/QClipboard>
#include <QtGui/QColor>
#include <QtGui/QGuiApplication>
#include <QtGui/QKeySequence>
#include <QtGui/QTextCursor>
#include <QtGui/QTextDocument>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QLabel>
#include <QtWidgets/QListWidget>
#include <QtWidgets/QListWidgetItem>
#include <QtWidgets/QProgressBar>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QStyle>
#include <QtWidgets/QTextEdit>
#include <QtWidgets/QVBoxLayout>
#include <QtWidgets/QWidget>

#include <algorithm>
#include <utility>

namespace SparkleLauncher
{
	static constexpr int kMaxOperationOutputCharacters = 128 * 1024;
	static constexpr int kMaxOperationOutputBlocks = 2048;

	static bool IsActive(OperationStatus status)
	{
		return status == OperationStatus::Pending || status == OperationStatus::Running;
	}

	static int ProgressPercentage(quint64 completed, quint64 total)
	{
		if (total == 0)
		{
			return 0;
		}
		const quint64 boundedCompleted = std::min(completed, total);
		return static_cast<int>(static_cast<long double>(boundedCompleted) * 100.0L / static_cast<long double>(total));
	}

	static QString RunStateText(OperationStatus state)
	{
		switch (state)
		{
			case OperationStatus::Pending:
				return "Queued";
			case OperationStatus::Succeeded:
				return "Done";
			case OperationStatus::Skipped:
				return "Blocked";
			default:
				return QString::fromStdString(ToString(state));
		}
	}

	LauncherActivityPanel::LauncherActivityPanel(
	    const LauncherIconLibrary& icons,
	    const std::function<void(QWidget*)>& registerFocusable,
	    std::function<void(const QString&)> cancelRun,
	    QWidget* parent) :
	    QFrame(parent),
	    m_queuedIcon(icons.Icon(LauncherIcon::Queued, QColor(LauncherUi::Color::StateQueued))),
	    m_runningIcon(icons.Icon(LauncherIcon::Running, QColor(LauncherUi::Color::StateRunning))),
	    m_doneIcon(icons.Icon(LauncherIcon::Done, QColor(LauncherUi::Color::StateSuccess))),
	    m_canceledIcon(icons.Icon(LauncherIcon::Failed, QColor(LauncherUi::Color::StateWarning))),
	    m_failedIcon(icons.Icon(LauncherIcon::Failed, QColor(LauncherUi::Color::StateDestructive)))
	{
		setObjectName("ActivityBottomPanel");
		setMinimumHeight(LauncherUi::Activity::CollapsedHeight);
		setMaximumHeight(LauncherUi::Activity::CollapsedHeight);

		QVBoxLayout* layout = new QVBoxLayout(this);
		layout->setContentsMargins(0, 0, 0, 0);
		layout->setSpacing(0);
		layout->addWidget(CreateActivityHeader(registerFocusable), 0);

		m_detailsPanel = new QFrame(this);
		m_detailsPanel->setObjectName("ActivityDetailsPanel");
		QHBoxLayout* detailsLayout = new QHBoxLayout(m_detailsPanel);
		detailsLayout->setContentsMargins(0, 0, 0, 0);
		detailsLayout->setSpacing(0);
		detailsLayout->addWidget(CreateRunListPane(registerFocusable), 0);
		detailsLayout->addWidget(CreateOutputPane(icons, registerFocusable, std::move(cancelRun)), 1);
		layout->addWidget(m_detailsPanel, 1);

		SetExpanded(false);
	}

	QFrame* LauncherActivityPanel::CreateActivityHeader(const std::function<void(QWidget*)>& registerFocusable)
	{
		QFrame* header = new QFrame(this);
		header->setObjectName("ActivityHeader");
		QHBoxLayout* headerLayout = new QHBoxLayout(header);
		headerLayout->setContentsMargins(LauncherUi::Activity::HeaderMargins);
		headerLayout->setSpacing(LauncherUi::Space::Small);

		QLabel* activityTitle = new QLabel("Activity", header);
		activityTitle->setObjectName("OutputPaneLabel");
		headerLayout->addWidget(activityTitle, 0);
		headerLayout->addStretch(1);

		m_toggleOutputButton = new QPushButton(QString::fromLatin1(LauncherUi::Activity::ExpandGlyph), header);
		m_toggleOutputButton->setObjectName("ActivityToggleButton");
		m_toggleOutputButton->setFixedSize(LauncherUi::Activity::ToggleButtonSize);
		m_toggleOutputButton->setAccessibleName("Toggle Activity panel");
		registerFocusable(m_toggleOutputButton);
		connect(m_toggleOutputButton, &QPushButton::clicked, this, [this]() { SetExpanded(!m_bExpanded); });
		headerLayout->addWidget(m_toggleOutputButton, 0);
		return header;
	}

	QFrame* LauncherActivityPanel::CreateRunListPane(const std::function<void(QWidget*)>& registerFocusable)
	{
		QFrame* activityRail = new QFrame(m_detailsPanel);
		activityRail->setObjectName("ActivityRail");
		activityRail->setMinimumWidth(LauncherUi::Activity::ListWidth);
		QVBoxLayout* activityRailLayout = new QVBoxLayout(activityRail);
		activityRailLayout->setContentsMargins(LauncherUi::Activity::RailMargins);
		activityRailLayout->setSpacing(LauncherUi::Space::XSmall - 1);

		QLabel* activityHeader = new QLabel("Operations", activityRail);
		activityHeader->setObjectName("OutputPaneLabel");
		activityRailLayout->addWidget(activityHeader, 0);

		m_runList = new QListWidget(activityRail);
		m_runList->setObjectName("ActivityList");
		m_runList->setAccessibleName("Active operations and latest result");
		registerFocusable(m_runList);
		connect(m_runList, &QListWidget::currentItemChanged, this, [this](QListWidgetItem* current, QListWidgetItem*) { DisplaySelectedRunOutput(current); });
		activityRailLayout->addWidget(m_runList, 1);
		return activityRail;
	}

	QFrame* LauncherActivityPanel::CreateOutputPane(const LauncherIconLibrary& icons, const std::function<void(QWidget*)>& registerFocusable, std::function<void(const QString&)> cancelRun)
	{
		QFrame* outputPane = new QFrame(m_detailsPanel);
		outputPane->setObjectName("OutputPane");
		QVBoxLayout* outputLayout = new QVBoxLayout(outputPane);
		outputLayout->setContentsMargins(LauncherUi::Activity::OutputMargins);
		outputLayout->setSpacing(LauncherUi::Space::XSmall - 1);
		outputLayout->addLayout(CreateOutputControls(*outputPane, icons, registerFocusable, std::move(cancelRun)));

		m_selectedRunSummary = new QLabel("Select a run to view output.", outputPane);
		m_selectedRunSummary->setObjectName("ActivitySummary");
		m_selectedRunSummary->setAccessibleName("Selected activity summary");
		m_selectedRunSummary->setWordWrap(true);
		outputLayout->addWidget(m_selectedRunSummary);

		m_progressBar = new QProgressBar(outputPane);
		m_progressBar->setObjectName("ActivityProgress");
		m_progressBar->setAccessibleName("Selected activity progress");
		m_progressBar->setTextVisible(true);
		m_progressBar->setVisible(false);
		outputLayout->addWidget(m_progressBar);

		m_operationOutput = new QTextEdit(outputPane);
		m_operationOutput->setObjectName("OperationOutput");
		m_operationOutput->setReadOnly(true);
		m_noticeDocument = new QTextDocument(this);
		m_noticeDocument->setUndoRedoEnabled(false);
		m_operationOutput->setToolTip("Select a run to view its output.");
		m_operationOutput->setAccessibleName("Selected run output");
		m_operationOutput->setAccessibleDescription("Read-only output for the selected run.");
		m_operationOutput->setMinimumHeight(LauncherUi::OperationOutput::MinHeight);
		m_operationOutput->setMaximumHeight(LauncherUi::OperationOutput::MaxHeight);
		registerFocusable(m_operationOutput);
		outputLayout->addWidget(m_operationOutput);
		return outputPane;
	}

	QHBoxLayout* LauncherActivityPanel::CreateOutputControls(
	    QFrame& pane,
	    const LauncherIconLibrary& icons,
	    const std::function<void(QWidget*)>& registerFocusable,
	    std::function<void(const QString&)> cancelRun)
	{
		QHBoxLayout* outputHeaderLayout = new QHBoxLayout();
		outputHeaderLayout->setContentsMargins(0, 0, 0, 0);
		outputHeaderLayout->setSpacing(LauncherUi::Space::Small - 2);
		QLabel* outputHeader = new QLabel("Log", &pane);
		outputHeader->setObjectName("OutputPaneLabel");
		outputHeaderLayout->addWidget(outputHeader, 0);
		outputHeaderLayout->addStretch(1);

		m_cancelRunButton = new QPushButton("Cancel run", &pane);
		m_cancelRunButton->setObjectName("SecondaryButton");
		m_cancelRunButton->setAccessibleName("Cancel selected run");
		m_cancelRunButton->setVisible(false);
		registerFocusable(m_cancelRunButton);
		connect(
		    m_cancelRunButton,
		    &QPushButton::clicked,
		    this,
		    [this, cancelRun = std::move(cancelRun)]()
		    {
			    const QListWidgetItem* item = m_runList->currentItem();
			    if (item != nullptr)
			    {
				    cancelRun(item->data(Qt::UserRole).toString());
			    }
		    });
		outputHeaderLayout->addWidget(m_cancelRunButton);

		m_copyOutputButton = new QPushButton("Copy output", &pane);
		m_copyOutputButton->setObjectName("SecondaryButton");
		m_copyOutputButton->setIcon(icons.Icon(LauncherIcon::Copy, QColor(LauncherUi::Color::StateQueued)));
		m_copyOutputButton->setIconSize(QSize(LauncherUi::Icon::DefaultSize, LauncherUi::Icon::DefaultSize));
		m_copyOutputButton->setShortcut(QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_C));
		m_copyOutputButton->setToolTip("Copy the displayed output. Shortcut: Ctrl+Shift+C.");
		registerFocusable(m_copyOutputButton);
		connect(m_copyOutputButton, &QPushButton::clicked, this, [this]() { QGuiApplication::clipboard()->setText(m_operationOutput->toPlainText()); });
		outputHeaderLayout->addWidget(m_copyOutputButton, 0);
		return outputHeaderLayout;
	}

	void LauncherActivityPanel::ShowMessage(const QString& message)
	{
		m_noticeDocument->setDefaultFont(m_operationOutput->font());
		m_noticeDocument->setPlainText(message.right(kMaxOperationOutputCharacters));
		m_runList->setCurrentItem(nullptr);
		m_operationOutput->setDocument(m_noticeDocument);
		m_selectedRunSummary->setText("Workflow unavailable");
		m_selectedRunSummary->setProperty("RunState", QString());
		m_selectedRunSummary->style()->unpolish(m_selectedRunSummary);
		m_selectedRunSummary->style()->polish(m_selectedRunSummary);
		m_progressBar->hide();
		m_cancelRunButton->hide();
		SetExpanded(true);
	}

	void LauncherActivityPanel::RegisterRun(const QString& runId, const QString& title)
	{
		if (m_runs.contains(runId))
		{
			return;
		}

		QListWidgetItem* item = new QListWidgetItem(m_runList);
		item->setData(Qt::UserRole, runId);
		item->setSizeHint(QSize(0, LauncherUi::Activity::RowHeight));
		QTextDocument* output = new QTextDocument(this);
		output->setDefaultFont(m_operationOutput->font());
		output->setMaximumBlockCount(kMaxOperationOutputBlocks);

		auto run = m_runs.insert(runId, {item, OperationStatus::Pending, title, output});
		UpdateRunItem(*run);
		ShowRunOutput(runId);
		SetExpanded(m_bExpanded);
	}

	void LauncherActivityPanel::DisplayOperationStarted(const QString& runId)
	{
		auto run = m_runs.find(runId);
		if (run == m_runs.end() || run->State != OperationStatus::Pending)
		{
			return;
		}

		run->State = OperationStatus::Running;
		UpdateRunItem(*run);
		ShowRunOutput(runId);
		SetExpanded(true);
	}

	void LauncherActivityPanel::AppendOperationOutput(const QString& runId, const QString& outputText)
	{
		auto run = m_runs.find(runId);
		if (run == m_runs.end() || !IsActive(run->State))
		{
			return;
		}

		AppendRunOutput(*run, outputText);
		if (m_operationOutput->document() == run->Output)
		{
			m_operationOutput->moveCursor(QTextCursor::End);
			m_copyOutputButton->setEnabled(m_bExpanded && !run->Output->isEmpty());
		}
	}

	void LauncherActivityPanel::UpdateOperationProgress(const QString& runId, const QString& phase, quint64 completed, quint64 total)
	{
		auto run = m_runs.find(runId);
		if (run == m_runs.end() || run->State != OperationStatus::Running)
		{
			return;
		}

		run->bHasProgress = true;
		run->ProgressPhase = phase;
		run->ProgressCompleted = completed;
		run->ProgressTotal = total;
		UpdateRunItem(*run);
		if (run->Item == m_runList->currentItem())
		{
			ShowRunProgress(*run);
		}
	}

	static QString DescribeResult(const OperationRecord& result)
	{
		QString text = "\nResult: " + QString::fromStdString(ToString(result.Status)) + "\n";
		if (result.Failure)
		{
			const OperationFailure& failure = *result.Failure;
			text += "Problem type: " + QString::fromStdString(ToString(failure.Kind)) + "\n";
			text += "What failed: " + QString::fromStdString(failure.Summary) + "\n";
			text += "Next action: " + QString::fromStdString(failure.ExpectedAction) + "\n";
		}
		if (result.ExitCode)
		{
			text += QStringLiteral("Exit code: %1\n").arg(*result.ExitCode);
		}
		if (!result.LogPath.empty())
		{
			text += "Log: " + QString::fromStdWString(result.LogPath.wstring()) + "\n";
		}
		return text;
	}

	void LauncherActivityPanel::DisplayOperationFinished(const QString& runId, const OperationRecord& result)
	{
		auto run = m_runs.find(runId);
		if (run == m_runs.end() || !IsActive(run->State))
		{
			return;
		}

		run->State = result.Status;
		AppendRunOutput(*run, DescribeResult(result));
		UpdateRunItem(*run);

		// Switch the edit to the new result before releasing the previous document.
		ShowRunOutput(runId);
		const QString previousResult = std::exchange(m_latestResultId, runId);
		const auto previous = m_runs.find(previousResult);
		if (previous != m_runs.end())
		{
			delete previous->Item;
			delete previous->Output;
			m_runs.erase(previous);
		}
		SetExpanded(true);
	}

	void LauncherActivityPanel::AppendRunOutput(RunRecord& run, const QString& text)
	{
		if (text.isEmpty())
		{
			return;
		}

		const bool bSkipLineFeed = run.bOutputEndsWithCarriageReturn && text.startsWith('\n');
		run.bOutputEndsWithCarriageReturn = text.endsWith('\r');
		qsizetype start = std::max<qsizetype>(bSkipLineFeed ? 1 : 0, text.size() - kMaxOperationOutputCharacters);
		if (start < text.size() && text.at(start).isLowSurrogate())
		{
			++start;
		}

		QTextCursor cursor(run.Output);
		cursor.movePosition(QTextCursor::End);
		cursor.insertText(text.sliced(start));
		const int overflowCharacters = run.Output->characterCount() - 1 - kMaxOperationOutputCharacters;
		if (overflowCharacters > 0)
		{
			const bool bSplitsSurrogate = run.Output->characterAt(overflowCharacters).isLowSurrogate();
			cursor.setPosition(0);
			cursor.setPosition(overflowCharacters + (bSplitsSurrogate ? 1 : 0), QTextCursor::KeepAnchor);
			cursor.removeSelectedText();
		}
	}

	void LauncherActivityPanel::UpdateRunItem(const RunRecord& run)
	{
		QString stateText = RunStateText(run.State);
		if (run.State == OperationStatus::Running && run.ProgressTotal != 0)
		{
			stateText += QStringLiteral(" \u00b7 %1%").arg(ProgressPercentage(run.ProgressCompleted, run.ProgressTotal));
		}
		const QString caption = stateText + ": " + run.Title;
		run.Item->setText(caption);
		run.Item->setIcon(IconForState(run.State));
		run.Item->setData(Qt::UserRole + 1, stateText);
		run.Item->setData(Qt::AccessibleTextRole, caption);
		run.Item->setData(Qt::AccessibleDescriptionRole, "Launcher activity run " + RunStateText(run.State).toLower());
		run.Item->setToolTip(caption);
	}

	void LauncherActivityPanel::ShowRunOutput(const QString& runId)
	{
		const auto run = m_runs.constFind(runId);
		if (run == m_runs.constEnd())
		{
			return;
		}

		if (m_runList->currentItem() != run->Item)
		{
			m_runList->setCurrentItem(run->Item);
			return;
		}

		const OperationStatus state = run->State;
		m_cancelRunButton->setVisible(IsActive(state));
		const QString stateText = RunStateText(state);
		m_selectedRunSummary->setText(stateText + ": " + run->Title);
		m_selectedRunSummary->setProperty("RunState", stateText.toLower());
		m_selectedRunSummary->style()->unpolish(m_selectedRunSummary);
		m_selectedRunSummary->style()->polish(m_selectedRunSummary);

		ShowRunProgress(*run);

		const bool bCompactOutput = state == OperationStatus::Succeeded;
		m_operationOutput->setMinimumHeight(bCompactOutput ? LauncherUi::OperationOutput::MinHeight : LauncherUi::OperationOutput::ProminentMinHeight);
		m_operationOutput->setMaximumHeight(bCompactOutput ? LauncherUi::OperationOutput::CompactMaxHeight : LauncherUi::OperationOutput::MaxHeight);
		if (m_operationOutput->document() != run->Output)
		{
			m_operationOutput->setDocument(run->Output);
		}
		m_operationOutput->moveCursor(QTextCursor::End);
		m_copyOutputButton->setEnabled(m_bExpanded && !run->Output->isEmpty());
	}

	void LauncherActivityPanel::ShowRunProgress(const RunRecord& run)
	{
		const bool bShowProgress = run.State == OperationStatus::Running && run.bHasProgress;
		m_progressBar->setVisible(bShowProgress);
		if (!bShowProgress)
		{
			return;
		}
		if (run.ProgressTotal == 0)
		{
			m_progressBar->setRange(0, 0);
			m_progressBar->setFormat(run.ProgressPhase);
		}
		else
		{
			m_progressBar->setRange(0, 100);
			m_progressBar->setValue(ProgressPercentage(run.ProgressCompleted, run.ProgressTotal));
			m_progressBar->setFormat(QStringLiteral("%1 \u2014 %2/%3 (%p%)").arg(run.ProgressPhase).arg(run.ProgressCompleted).arg(run.ProgressTotal));
		}
		m_progressBar->setAccessibleDescription(m_progressBar->text());
	}

	bool LauncherActivityPanel::HasActiveRun() const
	{
		return std::any_of(m_runs.cbegin(), m_runs.cend(), [](const RunRecord& run) { return IsActive(run.State); });
	}

	QIcon LauncherActivityPanel::IconForState(OperationStatus state) const
	{
		switch (state)
		{
			case OperationStatus::Pending:
				return m_queuedIcon;
			case OperationStatus::Running:
				return m_runningIcon;
			case OperationStatus::Succeeded:
				return m_doneIcon;
			case OperationStatus::Skipped:
				return m_canceledIcon;
			case OperationStatus::Canceled:
				return m_canceledIcon;
			case OperationStatus::Failed:
				return m_failedIcon;
		}

		return {};
	}

	void LauncherActivityPanel::DisplaySelectedRunOutput(QListWidgetItem* currentItem)
	{
		if (currentItem == nullptr)
		{
			return;
		}

		const QString runId = currentItem->data(Qt::UserRole).toString();
		ShowRunOutput(runId);
		const auto run = m_runs.constFind(runId);
		const OperationStatus state = run == m_runs.constEnd() ? OperationStatus::Succeeded : run->State;
		if (state == OperationStatus::Running || state == OperationStatus::Skipped || state == OperationStatus::Canceled || state == OperationStatus::Failed)
		{
			SetExpanded(true);
		}
	}

	void LauncherActivityPanel::SetExpanded(bool bExpanded)
	{
		const bool bHasActivity = !m_runs.isEmpty() || !m_noticeDocument->isEmpty();
		bExpanded = bExpanded && bHasActivity;
		m_bExpanded = bExpanded;
		setMinimumHeight(bExpanded ? LauncherUi::Activity::ExpandedHeight : LauncherUi::Activity::CollapsedHeight);
		setMaximumHeight(bExpanded ? LauncherUi::Activity::ExpandedHeight : LauncherUi::Activity::CollapsedHeight);
		m_detailsPanel->setVisible(bExpanded);
		m_operationOutput->setVisible(bExpanded);

		m_toggleOutputButton->setEnabled(bHasActivity);
		m_toggleOutputButton->setVisible(bHasActivity);
		m_toggleOutputButton->setText(QString::fromLatin1(bExpanded ? LauncherUi::Activity::CollapseGlyph : LauncherUi::Activity::ExpandGlyph));
		m_toggleOutputButton->setToolTip(bExpanded ? "Minimize operation output." : "Show operation output.");
		m_toggleOutputButton->setAccessibleDescription(m_toggleOutputButton->toolTip());

		const bool bCanCopyOutput = bExpanded && !m_operationOutput->document()->isEmpty();
		m_copyOutputButton->setVisible(bExpanded);
		m_copyOutputButton->setEnabled(bCanCopyOutput);
	}
}
