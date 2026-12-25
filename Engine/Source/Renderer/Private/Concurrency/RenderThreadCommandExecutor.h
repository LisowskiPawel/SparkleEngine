// Carries out the game thread's commands on the render thread and owns everything that lives only there.

#pragma once

#include "Concurrency/RenderThreadCommand.h"
#include "Core/Public/Threading/ThreadOwnership.h"
#include "Renderer/Public/Viewport/ViewportPresentationSnapshot.h"

#include <memory>

class FramePipeline;
class RhiDeviceResources;
class PipelineStateCache;
class RhiExternalCapture;
class TaskLanes;
class Window;
struct RhiDeviceDesc;

class RenderThreadCommandExecutor final
{
public:
	RenderThreadCommandExecutor(Window& window, const RhiDeviceDesc& deviceLaunch, const TaskLanes& tasks, bool bUiRenderPackets);
	~RenderThreadCommandExecutor() noexcept;

	RenderThreadCommandExecutor(const RenderThreadCommandExecutor&) = delete;
	RenderThreadCommandExecutor& operator=(const RenderThreadCommandExecutor&) = delete;

	void Execute(RenderThreadCommand command);
	void CompleteViewportCapture();
	ViewportPresentationSnapshot GetViewportPresentation() const;

private:
	void Shutdown() noexcept;
	void Execute(RenderFrameCommand& command) noexcept;
	void Execute(RenderResizeCommand& command);
	void Execute(RenderViewportCommand& command);
	void Execute(RenderReloadShadersCommand& command) noexcept;
	void Execute(RenderCaptureCommand& command);
	void Execute(RenderCVarCommand& command);
	#if SPARKLE_WITH_EXTERNAL_CAPTURE
	void Execute(RenderExternalCaptureCommand& command);
	#endif

	Threading::OwnerThread m_owner{"RenderThread renderer state"};
	std::unique_ptr<RhiDeviceResources> m_deviceResources;
	std::unique_ptr<PipelineStateCache> m_pipelineStateCache;
	std::unique_ptr<FramePipeline> m_pipeline;
	const TaskLanes& m_tasks;
	bool m_bRegisteredOnFrameLane = false;
	#if SPARKLE_WITH_EXTERNAL_CAPTURE
	RhiExternalCapture* m_externalCapture = nullptr;
	#endif
};
