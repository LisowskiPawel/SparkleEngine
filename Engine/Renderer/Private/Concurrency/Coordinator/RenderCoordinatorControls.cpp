#include "Concurrency/Coordinator/RenderCoordinator.h"

#include "Core/Public/Diagnostics/Error.h"
#if SPARKLE_WITH_EXTERNAL_CAPTURE
#include "RHI/Public/Diagnostics/RhiExternalCapture.h"
#endif

#include <utility>

void RenderCoordinator::SubmitRenderingSettings(EngineRenderingSettingsState settings)
{
	SubmitThreadCommand(RenderSettingsChangedCommand{std::move(settings)});
}

void RenderCoordinator::SubmitViewportRequest(ViewportRenderRequest request)
{
	SubmitThreadCommand(RenderViewportCommand{std::move(request)});
}

void RenderCoordinator::ReloadShaders()
{
	std::promise<void> completion;
	auto result = completion.get_future();
	SubmitThreadCommand(RenderReloadShadersCommand{std::move(completion)});
	result.get();
}

CVarControlResult RenderCoordinator::ExecuteConsoleVariables(CVarControlRequest request)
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

EngineRenderingSettingsState RenderCoordinator::CaptureRenderingSettings()
{
	std::promise<EngineRenderingSettingsState> completion;
	auto result = completion.get_future();
	SubmitThreadCommand(RenderSettingsCaptureCommand{std::move(completion)});
	return result.get();
}

std::future<RhiCaptureReadback> RenderCoordinator::RequestViewportCapture()
{
	m_producerOwner.AssertAccess();
	std::promise<RhiCaptureReadback> completion;
	auto result = completion.get_future();
	const auto admission = m_threadCommandQueue.TryPush(RenderCaptureCommand{std::move(completion)});
	if (admission != RenderThreadCommandAdmission::Accepted)
	{
		const char* reason = admission == RenderThreadCommandAdmission::Full ? "Render request capacity is full." : "Render owner is closed.";
		throw Diagnostics::Error(reason);
	}
	return result;
}

void RenderCoordinator::RequestExternalCapture(std::uint64_t viewportGeneration) noexcept
{
	m_producerOwner.AssertAccess();
	#if SPARKLE_WITH_EXTERNAL_CAPTURE
	auto* capture = m_deviceLaunch.ExternalCapture;
	const auto id = capture ? capture->Reserve(viewportGeneration) : 0;
	if (id != 0 && m_threadCommandQueue.TryPush(RenderExternalCaptureCommand{id}) != RenderThreadCommandAdmission::Accepted)
	{
		capture->Reject(id, "Render command queue rejected capture admission.");
	}
	#else
	(void) viewportGeneration;
	#endif
}
