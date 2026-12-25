// The requests the game thread makes of the render thread outside the regular frame.

#include "Concurrency/RenderThread.h"

#include "Core/Public/Diagnostics/Error.h"
#if SPARKLE_WITH_EXTERNAL_CAPTURE
#include "RHI/Public/Diagnostics/RhiExternalCapture.h"
#endif

#include <utility>

void RenderThread::SubmitViewportRequest(ViewportRenderRequest request)
{
	SubmitThreadCommand(RenderViewportCommand{std::move(request)});
}

void RenderThread::ReloadShaders()
{
	std::promise<void> completion;
	auto result = completion.get_future();
	SubmitThreadCommand(RenderReloadShadersCommand{std::move(completion)});
	result.get();
}

CVarControlResult RenderThread::ExecuteConsoleVariables(CVarControlRequest request)
{
	std::promise<CVarControlResult> completion;
	auto result = completion.get_future();
	SubmitThreadCommand(RenderCVarCommand{std::move(request), std::move(completion)});

	try
	{
		return result.get();
	}
	catch (const std::exception& error)
	{
		return {.Error = error.what()};
	}
}

std::future<RhiCaptureReadback> RenderThread::RequestViewportCapture()
{
	m_producerOwner.AssertAccess();
	std::promise<RhiCaptureReadback> completion;
	auto result = completion.get_future();
	const RenderThreadCommandAdmission admission = m_threadCommandQueue.TryPush(RenderCaptureCommand{std::move(completion)});
	if (admission != RenderThreadCommandAdmission::Accepted)
	{
		const char* reason = admission == RenderThreadCommandAdmission::Full ? "Render request capacity is full." : "Render owner is closed.";
		throw Diagnostics::Error(reason);
	}
	return result;
}

void RenderThread::RequestExternalCapture([[maybe_unused]] std::uint64_t viewportGeneration) noexcept
{
	m_producerOwner.AssertAccess();
	#if SPARKLE_WITH_EXTERNAL_CAPTURE
	RhiExternalCapture* const capture = m_deviceLaunch.ExternalCapture;
	const std::uint64_t id = capture ? capture->Reserve(viewportGeneration) : 0;
	if (id != 0 && m_threadCommandQueue.TryPush(RenderExternalCaptureCommand{id}) != RenderThreadCommandAdmission::Accepted)
	{
		capture->Reject(id, "Render command queue rejected capture admission.");
	}
	#endif
}
