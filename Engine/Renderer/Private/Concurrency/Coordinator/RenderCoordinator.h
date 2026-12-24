#pragma once

#include "Renderer/Public/Viewport/ViewportPresentationSnapshot.h"

#include "Concurrency/Control/RenderThreadCommandQueue.h"
#include "RHI/Public/Device/RhiDeviceLaunch.h"
#include "Renderer/Public/Concurrency/RendererExecutionConfig.h"
#include "Renderer/Public/Viewport/ViewportContracts.h"
#include "Core/Public/Events/ScopedEventHandle.h"
#include "Core/Public/Threading/ThreadOwnership.h"

#include <atomic>
#include <chrono>
#include <cstdint>
#include <future>
#include <mutex>
#include <optional>
#include <semaphore>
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

	void StartRenderThread(RendererExecutionConfig config);
	void RenderThreadMain(const RendererExecutionConfig& config, std::promise<void> started);
	void ProcessRenderThreadCommands(RendererExecutionContext& context);
	void SettleAbandonedWork() noexcept;
	void PublishReadState(RendererExecutionContext& context);
	void SubmitThreadCommand(RenderThreadCommand command);
	void SubmitResize();

	Window* m_window = nullptr;
	RhiDeviceLaunch m_deviceLaunch;
	Threading::OwnerThread m_producerOwner{"RenderCoordinator producer"};
	// Bounds frames that are queued or rendering; the command queue alone defines their order.
	std::counting_semaphore<> m_frameSlots{RendererExecutionConfig::FrameQueueCapacity};
	RenderThreadCommandQueue m_threadCommandQueue{RenderThreadCommandCapacity};
	std::thread m_renderThread;
	ScopedEventHandle m_resizeHandle;
	std::optional<RenderFrameCommand> m_pendingFrame;
	std::optional<UiRenderPacket> m_pendingUi;
	mutable std::mutex m_readStateMutex;
	ViewportPresentationSnapshot m_publishedViewportPresentation;
	std::atomic<std::uint64_t> m_shaderGeneration{0};
};
