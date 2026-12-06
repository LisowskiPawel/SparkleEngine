#include "PCH.h"
#include "Concurrency/Coordinator/RenderCoordinator.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Concurrency/Coordinator/RendererExecutionContext.h"

#include <algorithm>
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

ViewportCaptureAdmission RenderCoordinator::RequestViewportCapture(ViewportCaptureRequest request)
{
	m_producerOwner.AssertAccess();
	std::lock_guard lock(m_readStateMutex);

	const auto slot = std::find_if(m_outstandingViewportCaptures.begin(), m_outstandingViewportCaptures.end(), [](ViewportCaptureId candidate) { return !candidate; });

	if (slot == m_outstandingViewportCaptures.end())
	{
		return {.Status = ViewportCaptureAdmissionStatus::Full};
	}
	if (m_nextViewportCaptureId == 0)
	{
		Diagnostics::Fatal(g_renderCoordinatorLogger, __FILE__, __LINE__, "Viewport capture identity exhausted.");
	}
	const ViewportCaptureId id{m_nextViewportCaptureId};
	const std::uint64_t sequenceNumber = IssueThreadCommandSequence();
	RenderCaptureCommand captureCommand{id, std::move(request)};
	RenderThreadCommand threadCommand{sequenceNumber, RendererExecutionControl{std::move(captureCommand)}};
	const RenderThreadCommandAdmission admission = m_threadCommandQueue.TryPush(std::move(threadCommand));

	if (admission == RenderThreadCommandAdmission::Full)
	{
		return {.Status = ViewportCaptureAdmissionStatus::Full};
	}
	if (admission == RenderThreadCommandAdmission::Closed)
	{
		return {.Status = ViewportCaptureAdmissionStatus::Closed};
	}
	*slot = id;
	++m_nextViewportCaptureId;
	return {.Status = ViewportCaptureAdmissionStatus::Accepted, .Id = id};
}

bool RenderCoordinator::TryTakeViewportCapture(ViewportCaptureId id, ViewportCaptureReadback& readback)
{
	m_producerOwner.AssertAccess();
	if (!id)
	{
		return false;
	}
	std::lock_guard lock(m_readStateMutex);

	const auto completion = std::find_if(
	    m_publishedViewportCaptures.begin(),
	    m_publishedViewportCaptures.end(),
	    [id](const ViewportCaptureCompletion& candidate) { return candidate.Id.Value == id.Value; });

	if (completion == m_publishedViewportCaptures.end())
	{
		return false;
	}
	readback = std::move(completion->Readback);
	m_publishedViewportCaptures.erase(completion);

	const auto slot = std::find_if(m_outstandingViewportCaptures.begin(), m_outstandingViewportCaptures.end(), [id](ViewportCaptureId candidate) { return candidate.Value == id.Value; });

	if (slot == m_outstandingViewportCaptures.end())
	{
		Diagnostics::Fatal(g_renderCoordinatorLogger, __FILE__, __LINE__, "Viewport completion has no outstanding capture owner.");
	}
	*slot = {};
	return true;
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

void RenderCoordinator::FailOutstandingViewportCaptures() noexcept
{
	std::lock_guard lock(m_readStateMutex);
	for (ViewportCaptureId id : m_outstandingViewportCaptures)
	{
		const bool bDuplicateCaptureCompletion = !id
		    || std::any_of(m_publishedViewportCaptures.begin(), m_publishedViewportCaptures.end(), [id](const ViewportCaptureCompletion& completion) { return completion.Id.Value == id.Value; });

		if (bDuplicateCaptureCompletion)
		{
			continue;
		}

		m_publishedViewportCaptures.push_back(
		    ViewportCaptureCompletion{.Id = id, .Readback = {.Result = {.Status = ViewportCaptureStatus::Failed, .FailureReason = "Render owner stopped before viewport readback completed"}}});
	}
}

void RenderCoordinator::PublishReadState(RendererExecutionContext& context)
{
	{
		std::lock_guard lock(m_readStateMutex);
		m_publishedViewportPresentation = ViewportPresentationSnapshot{.Products = context.GetViewportRenderProducts(), .Texture = context.GetViewportPresentationTexture()};

		std::vector<ViewportCaptureCompletion> captures = context.TakeCompletedViewportCaptures();
		for (ViewportCaptureCompletion& capture : captures)
		{
			m_publishedViewportCaptures.push_back(std::move(capture));
		}
	}
	m_shaderGeneration.store(context.GetShaderGeneration(), std::memory_order_release);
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
	const std::uint64_t sequenceNumber = IssueThreadCommandSequence();
	const RenderExternalCaptureCommand command{admission.RequestId};
	RenderThreadCommand threadCommand{sequenceNumber, RendererExecutionControl{command}};
	const auto result = m_threadCommandQueue.TryPush(std::move(threadCommand));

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
