#pragma once

#include "SparkleLauncher/OperationModel.h"

#include <QtCore/QString>
#include <QtGui/QIcon>
#include <QtWidgets/QFrame>

#include <functional>

class QHBoxLayout;
class QListWidget;
class QPushButton;
class QTextEdit;
class QTextDocument;
class QWidget;

namespace SparkleLauncher
{
	class LauncherIconLibrary;

	class LauncherActivityPanel final : public QFrame
	{
	public:
		LauncherActivityPanel(const LauncherIconLibrary& icons, const std::function<void(QWidget*)>& registerFocusable, std::function<void(const QString&)> cancelRun, QWidget* parent = nullptr);

		void ShowMessage(const QString& message);
		void RegisterRun(const QString& runId, const QString& title);
		void DisplayOperationStarted(const QString& runId);
		void AppendOperationOutput(const QString& runId, const QString& outputText);
		void DisplayOperationFinished(const QString& runId, const OperationRecord& result);
		void ShowRunOutput(const QString& runId);

	private:
		struct RunItem;

		QIcon IconForState(OperationStatus state) const;
		QFrame* CreateActivityHeader(const std::function<void(QWidget*)>& registerFocusable);
		QFrame* CreateRunListPane(const std::function<void(QWidget*)>& registerFocusable);
		QFrame* CreateOutputPane(const LauncherIconLibrary& icons, const std::function<void(QWidget*)>& registerFocusable, std::function<void(const QString&)> cancelRun);
		QHBoxLayout* CreateOutputControls(QFrame& pane, const LauncherIconLibrary& icons, const std::function<void(QWidget*)>& registerFocusable, std::function<void(const QString&)> cancelRun);
		RunItem* FindRun(const QString& runId) const;
		void SelectRun(RunItem& run);
		void DisplayRunOutput(const RunItem& run);
		static void AppendRunOutput(RunItem& run, const QString& text);
		void UpdateRunItem(RunItem& run, OperationStatus state);
		void SetExpanded(bool bExpanded);

		QFrame* m_detailsPanel = nullptr;
		QListWidget* m_runList = nullptr;
		QTextEdit* m_operationOutput = nullptr;
		QTextDocument* m_noticeDocument = nullptr;
		QPushButton* m_toggleOutputButton = nullptr;
		QPushButton* m_copyOutputButton = nullptr;
		QPushButton* m_cancelRunButton = nullptr;
		RunItem* m_latestResult = nullptr;
		QIcon m_queuedIcon;
		QIcon m_runningIcon;
		QIcon m_doneIcon;
		QIcon m_canceledIcon;
		QIcon m_failedIcon;
	};
}
