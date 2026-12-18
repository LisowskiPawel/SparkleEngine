#pragma once

#include "Operations/LauncherOperationExecution.h"
#include "SparkleLauncher/OperationModel.h"

#include <QtCore/QMetaType>
#include <QtCore/QObject>
#include <QtCore/QString>
#include <QtCore/QStringDecoder>

#include <map>
#include <memory>
#include <string>

namespace SparkleLauncher
{
	class LauncherOperationService;

	class LauncherBackend final : public QObject
	{
		Q_OBJECT

	public:
		explicit LauncherBackend(QObject* parent = nullptr);
		~LauncherBackend() override;

		void RunOperation(const QString& runId, LauncherOperationInputs inputs);
		bool CancelOperation(const QString& runId);

	signals:
		void OperationStarted(const QString& runId);
		void OperationOutputReceived(const QString& runId, const QString& outputText);
		void OperationFinished(const QString& runId, const OperationRecord& result);

	private:
		void QueueOperationOutput(QString runId, std::string outputText);
		void QueueOperationFinished(QString runId, OperationRecord record);

		std::map<QString, QStringDecoder> m_outputDecoders;
		std::unique_ptr<LauncherOperationService> m_operationService;
	};
}

Q_DECLARE_METATYPE(SparkleLauncher::OperationRecord)
