#include "PCH.h"
#include "Concurrency/Coordinator/RenderCoordinator.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Concurrency/Coordinator/RendererExecutionContext.h"

#include <limits>
#include <memory>
#include <utility>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_renderCoordinatorLogger, "Renderer.Coordinator");

template <typename TResult> TResult RenderCoordinator::ExtractControlResult(RenderControlResult result)
{
	if (RenderControlError* error = std::get_if<RenderControlError>(&result))
	{
		throw Diagnostics::Error(error->Message);
	}
	if (TResult* value = std::get_if<TResult>(&result))
	{
		return std::move(*value);
	}
	Diagnostics::Fatal(g_renderCoordinatorLogger, __FILE__, __LINE__, "Render control returned an incompatible payload.");
}

void RenderCoordinator::ReloadShaders()
{
	m_producerOwner.AssertAccess();

	const auto completion = std::make_shared<RenderControlCompletion>();
	RenderControlResult result = ExecuteSynchronousControl(RenderReloadShadersCommand{completion}, *completion);
	(void) ExtractControlResult<std::monostate>(std::move(result));
}

std::uint64_t RenderCoordinator::GetShaderGeneration() const noexcept
{
	m_producerOwner.AssertAccess();
	return m_shaderGeneration.load(std::memory_order_acquire);
}

RendererMemoryDiagnosticsSnapshot RenderCoordinator::CaptureMemoryDiagnostics()
{
	m_producerOwner.AssertAccess();

	const auto completion = std::make_shared<RenderControlCompletion>();
	RenderControlResult result = ExecuteSynchronousControl(RenderMemoryDiagnosticsCommand{completion}, *completion);
	return ExtractControlResult<RendererMemoryDiagnosticsSnapshot>(std::move(result));
}

void RenderCoordinator::CancelPendingControls() noexcept
{
	m_threadCommandQueue.Close();
	for (RenderThreadCommand& command : m_threadCommandQueue.Drain())
	{
		RendererExecutionControl* control = std::get_if<RendererExecutionControl>(&command.Payload);
		if (control == nullptr)
		{
			continue;
		}

		std::visit(
		    [this](auto& pending)
		    {
			    if constexpr (requires { pending.Completion; })
			    {
				    pending.Completion->Cancel();
			    }
#if SPARKLE_WITH_EXTERNAL_CAPTURE
			    else if constexpr (std::is_same_v<std::decay_t<decltype(pending)>, RenderExternalCaptureCommand>)
			    {
				    if (m_deviceLaunch.ExternalCapture)
				    {
					    m_deviceLaunch.ExternalCapture->Reject(pending.RequestId, "Render owner stopped before capture began.");
				    }
			    }
#endif
		    },
		    *control);
	}
}

CVarControlResult RenderCoordinator::ExecuteConsoleVariables(CVarControlRequest request)
{
	m_producerOwner.AssertAccess();

	const auto completion = std::make_shared<RenderControlCompletion>();
	RenderControlResult result = ExecuteSynchronousControl(RenderCVarCommand{std::move(request), completion}, *completion);

	if (auto* error = std::get_if<RenderControlError>(&result))
	{
		return {.Error = std::move(error->Message)};
	}
	return std::get<CVarControlResult>(std::move(result));
}

EngineRenderingSettingsState RenderCoordinator::CaptureRenderingSettings()
{
	m_producerOwner.AssertAccess();

	const auto completion = std::make_shared<RenderControlCompletion>();
	RenderControlResult result = ExecuteSynchronousControl(RenderSettingsCaptureCommand{completion}, *completion);
	return ExtractControlResult<EngineRenderingSettingsState>(std::move(result));
}

void RenderCoordinator::SubmitThreadCommand(RenderThreadCommandPayload payload, RenderControlCompletion* completion)
{
	m_producerOwner.AssertAccess();
	const std::uint64_t sequenceNumber = IssueThreadCommandSequence();
	RenderThreadCommand command{sequenceNumber, std::move(payload)};
	if (!m_threadCommandQueue.WaitPush(std::move(command)))
	{
		if (completion)
		{
			completion->Cancel();
		}
		else
		{
			Diagnostics::Fatal(g_renderCoordinatorLogger, __FILE__, __LINE__, "Render-thread command queue rejected submission after closing.");
		}
	}
}

RenderControlResult RenderCoordinator::ExecuteSynchronousControl(RendererExecutionControl command, RenderControlCompletion& completion)
{
	SubmitThreadCommand(std::move(command), &completion);
	return completion.Wait();
}

RenderThreadCommandAdmission RenderCoordinator::TrySubmitControl(RendererExecutionControl control)
{
	const std::uint64_t sequenceNumber = IssueThreadCommandSequence();
	return m_threadCommandQueue.TryPush(RenderThreadCommand{sequenceNumber, std::move(control)});
}

std::uint64_t RenderCoordinator::IssueThreadCommandSequence() noexcept
{
	if (m_nextThreadCommandSequence == 0)
	{
		Diagnostics::Fatal(g_renderCoordinatorLogger, __FILE__, __LINE__, "Render-thread command sequence identity exhausted.");
	}

	const std::uint64_t sequenceNumber = m_nextThreadCommandSequence;
	m_nextThreadCommandSequence = sequenceNumber == (std::numeric_limits<std::uint64_t>::max)() ? 0 : sequenceNumber + 1;
	return sequenceNumber;
}

ExternalCaptureAdmission RenderCoordinator::RequestExternalCapture(std::uint64_t viewportGeneration) noexcept
{
	m_producerOwner.AssertAccess();
#if SPARKLE_WITH_EXTERNAL_CAPTURE
	RhiExternalCapture* capture = m_deviceLaunch.ExternalCapture;
	if (!capture)
	{
		return {};
	}
	const auto admission = capture->Reserve(viewportGeneration);
	if (admission.Status != ExternalCaptureAdmissionStatus::Accepted)
	{
		return admission;
	}
	const RenderThreadCommandAdmission result = TrySubmitControl(RenderExternalCaptureCommand{admission.RequestId});

	if (result != RenderThreadCommandAdmission::Accepted)
	{
		capture->Reject(admission.RequestId, "Render command queue rejected capture admission.");
		return {.Status = result == RenderThreadCommandAdmission::Full ? ExternalCaptureAdmissionStatus::Full : ExternalCaptureAdmissionStatus::Closed};
	}
	return admission;
#else
	(void) viewportGeneration;
	return {};
#endif
}
