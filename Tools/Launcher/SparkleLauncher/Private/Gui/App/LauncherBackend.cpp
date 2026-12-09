#include "Gui/App/LauncherBackend.h"

#include "Gui/Operations/LauncherOperationService.h"
#include "Operations/LauncherOperationExecution.h"

#include <QtCore/QByteArrayView>
#include <QtCore/QMetaObject>

#include <memory>
#include <string>
#include <string_view>
#include <utility>

namespace SparkleLauncher
{
	LauncherBackend::LauncherBackend(QObject* parent) :
	    QObject(parent)
	{
		qRegisterMetaType<OperationRecord>();
		m_operationService = std::make_unique<LauncherOperationService>();
	}

	LauncherBackend::~LauncherBackend() = default;

	void LauncherBackend::RunOperation(LauncherOperationRequest request)
	{
		const QString runId = request.RunId.isEmpty() ? request.OperationId : request.RunId;
		const auto displayName = FindLauncherOperationDisplayName(request.OperationId.toStdString());
		if (!displayName)
		{
			OperationRecord rejected = MakeOperationRecord(request.OperationId.toStdString(), request.OperationId.toStdString());
			SetOperationFailure(rejected, OperationProblemKind::Planning, "Unknown launcher operation.", "Select an available workflow, refresh the launcher, then retry.");
			MarkOperationFinished(rejected, OperationStatus::Failed);
			emit OperationFinished(runId, rejected);
			return;
		}

		m_operationService->Launch(
		    std::move(request),
		    std::string(*displayName),
		    [this, runId]() { QMetaObject::invokeMethod(this, [this, runId]() { emit OperationStarted(runId); }, Qt::QueuedConnection); },
		    [this, runId](std::string_view output) { QueueOperationOutput(runId, std::string(output)); },
		    [this, runId](OperationRecord record) { QueueOperationFinished(runId, std::move(record)); });
	}

	bool LauncherBackend::CancelOperation(const QString& runId)
	{
		return !runId.isEmpty() && m_operationService->Cancel(runId.toStdString());
	}

	void LauncherBackend::QueueOperationOutput(QString runId, std::string outputText)
	{
		QMetaObject::invokeMethod(
		    this,
		    [this, runId = std::move(runId), outputText = std::move(outputText)]
		    {
			    auto decoder = m_outputDecoders.try_emplace(runId, QStringDecoder::Utf8).first;
			    const QByteArrayView bytes(outputText.data(), static_cast<qsizetype>(outputText.size()));
			    const QString text = decoder->second(bytes);
			    if (!text.isEmpty())
			    {
				    emit OperationOutputReceived(runId, text);
			    }
		    },
		    Qt::QueuedConnection);
	}

	void LauncherBackend::QueueOperationFinished(QString runId, OperationRecord record)
	{
		QMetaObject::invokeMethod(
		    this,
		    [this, runId = std::move(runId), record = std::move(record)]
		    {
			    const auto decoder = m_outputDecoders.find(runId);
			    if (decoder != m_outputDecoders.end())
			    {
				    QChar trailing;
				    const auto result = decoder->second.finalize(&trailing, 1);
				    if (result.next != &trailing)
				    {
					    emit OperationOutputReceived(runId, QString(trailing));
				    }
				    m_outputDecoders.erase(decoder);
			    }
			    emit OperationFinished(runId, record);
		    },
		    Qt::QueuedConnection);
	}
}
