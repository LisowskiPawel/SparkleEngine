#pragma once

#include "Renderer/Public/Viewport/ViewportPresentationSnapshot.h"

#include "Concurrency/Control/RenderThreadCommandQueue.h"
#include "Concurrency/FrameQueue/RenderExecutionRequest.h"
#include "Concurrency/FrameQueue/RenderFrameQueue.h"
#include "RHI/Public/Device/RhiDeviceLaunch.h"
#include "Renderer/Public/Concurrency/RendererExecutionConfig.h"
#include "Renderer/Public/Viewport/ViewportContracts.h"
#include "Core/Public/Events/ScopedEventHandle.h"
#include "Core/Public/Threading/ThreadOwnership.h"

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstdint>
#include <exception>
#include <future>
#include <mutex>
#include <optional>
#include <thread>

class RendererExecutionContext;
class Window;

class RenderCoordinator final
{
public:
	RenderCoordinator(Window& window, RendererExecutionConfig config, RhiDeviceLaunch deviceLaunch);
	~RenderCoordinator() noexcept;

	RenderCoordinator(const RenderCoordinator&) = delete;
	RenderCoordinator& operator=(const RenderCoordinator&) = delete;

	void StageFrameSubmission(RenderFrameSubmission submission, std::chrono::duration<double> unscaledDelta);
	void StageUiRenderPacket(UiRenderPacket packet);
	void SubmitRenderingSettings(EngineRenderingSettingsState settings);
	EngineRenderingSettingsState CaptureRenderingSettings();
	CVarControlResult ExecuteConsoleVariables(CVarControlRequest request);
	void SubmitViewportRequest(ViewportRenderRequest request);
	void RenderFrame();

	ViewportPresentationSnapshot GetViewportPresentation() const;
	void ReloadShaders();
	std::uint64_t GetShaderGeneration() const noexcept;
	std::future<RhiCaptureReadback> RequestViewportCapture();

	void RequestExternalCapture(std::uint64_t viewportGeneration) noexcept;

private:
	static constexpr std::size_t RenderThreadCommandCapacity = 64;

	template <typename TResult> static TResult ExtractControlResult(RenderControlResult result);

	void StartRenderThread(RendererExecutionConfig config);
	RenderExecutionRequest TakePendingExecutionRequest();
	void SubmitFrame();
	void RenderThreadMain(const RendererExecutionConfig& config);
	bool ReportRenderThreadStart(std::exception_ptr failure);
	void ProcessRenderThreadCommands(RendererExecutionContext& context);
	void ProcessCommand(RendererExecutionContext& context, RenderThreadCommand command);
	void ExecuteFrame(RendererExecutionContext& context, RenderFrameQueueTicket ticket);
	void SettleAbandonedWork() noexcept;
	void CancelPendingControls() noexcept;
	void PublishReadState(RendererExecutionContext& context);
	void SubmitThreadCommand(RenderThreadCommandPayload payload, RenderControlCompletion* completion = nullptr);
	RenderThreadCommandAdmission TrySubmitControl(RendererExecutionControl control);
	RenderControlResult ExecuteSynchronousControl(RendererExecutionControl command, RenderControlCompletion& completion);
	std::uint64_t IssueThreadCommandSequence() noexcept;
	void SubmitResize();

	Window* m_window = nullptr;
	RhiDeviceLaunch m_deviceLaunch;
	Threading::OwnerThread m_producerOwner{"RenderCoordinator producer"};
	RenderFrameQueue m_frameQueue;
	RenderThreadCommandQueue m_threadCommandQueue{RenderThreadCommandCapacity};
	std::thread m_renderThread;
	ScopedEventHandle m_resizeHandle;
	std::optional<RenderExecutionRequest> m_pendingExecution;
	std::optional<UiRenderPacket> m_pendingUi;
	std::uint64_t m_nextThreadCommandSequence = 1;
	std::uint64_t m_lastConsumedThreadCommandSequence = 0;
	std::mutex m_startMutex;
	std::condition_variable m_startedCondition;
	bool m_bStartReported = false;
	std::exception_ptr m_startFailure;
	mutable std::mutex m_readStateMutex;
	ViewportPresentationSnapshot m_publishedViewportPresentation;
	std::atomic<std::uint64_t> m_shaderGeneration{0};
};
