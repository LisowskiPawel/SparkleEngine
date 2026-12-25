// The render thread as the game thread sees it: the only way to hand it frames and requests, in order and without outrunning it.

#pragma once

#include "Renderer/Public/Viewport/ViewportPresentationSnapshot.h"

#include "Concurrency/RenderThreadCommandQueue.h"
#include "RHI/Public/Device/RhiDeviceDesc.h"
#include "Renderer/Public/Viewport/ViewportContracts.h"
#include "Core/Public/Events/ScopedEventHandle.h"
#include "Core/Public/Threading/ThreadOwnership.h"

#include <chrono>
#include <cstdint>
#include <future>
#include <mutex>
#include <optional>
#include <semaphore>
#include <thread>

class RenderThreadCommandExecutor;
class TaskLanes;
class Window;

class RenderThread final
{
public:
	RenderThread(Window& window, RhiDeviceDesc deviceLaunch, const TaskLanes& tasks, bool bUiRenderPackets);
	~RenderThread() noexcept;

	RenderThread(const RenderThread&) = delete;
	RenderThread& operator=(const RenderThread&) = delete;

	void StageFrameSubmission(RenderFrameSubmission submission, std::chrono::duration<double> unscaledDelta);
	void StageUiRenderPacket(UiRenderPacket packet);
	CVarControlResult ExecuteConsoleVariables(CVarControlRequest request);
	void SubmitViewportRequest(ViewportRenderRequest request);
	void RenderFrame();

	ViewportPresentationSnapshot GetViewportPresentation() const;
	void ReloadShaders();
	std::future<RhiCaptureReadback> RequestViewportCapture();

	void RequestExternalCapture(std::uint64_t viewportGeneration) noexcept;

private:
	static constexpr std::size_t RenderThreadCommandCapacity = 64;
	static constexpr std::uint32_t FrameQueueCapacity = 2;

	void StartRenderThread();
	void RenderThreadMain(std::promise<void> started);
	void ProcessRenderThreadCommands(RenderThreadCommandExecutor& executor);
	void SettleAbandonedWork() noexcept;
	void PublishReadState(RenderThreadCommandExecutor& executor);
	void SubmitThreadCommand(RenderThreadCommand command);
	void SubmitResize();

	Window* m_window = nullptr;
	RhiDeviceDesc m_deviceLaunch;
	const TaskLanes& m_tasks;
	const bool m_bUiRenderPackets;
	Threading::OwnerThread m_producerOwner{"RenderThread producer"};
	// Bounds frames that are queued or rendering; the command queue alone defines their order.
	std::counting_semaphore<> m_frameSlots{FrameQueueCapacity};
	RenderThreadCommandQueue m_threadCommandQueue{RenderThreadCommandCapacity};
	std::thread m_renderThread;
	ScopedEventHandle m_resizeHandle;
	std::optional<RenderFrameCommand> m_pendingFrame;
	std::optional<UiRenderPacket> m_pendingUi;
	mutable std::mutex m_readStateMutex;
	ViewportPresentationSnapshot m_publishedViewportPresentation;
};
