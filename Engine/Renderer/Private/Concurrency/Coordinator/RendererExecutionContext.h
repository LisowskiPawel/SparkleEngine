#pragma once

#include "Concurrency/Control/RenderThreadCommand.h"
#include "Core/Public/Threading/ThreadOwnership.h"
#include "Renderer/Public/Viewport/ViewportPresentationSnapshot.h"

#include <cstdint>
#include <memory>

namespace enki
{
	class TaskScheduler;
}

class FramePipeline;
class RenderDeviceServices;
class RenderPassRuntimeCache;
class RhiExternalCapture;
class Window;
struct RhiDeviceLaunch;
struct RendererExecutionConfig;

// Owns the device services and every object that lives on the render thread.
class RendererExecutionContext final
{
public:
	RendererExecutionContext(Window& window, const RhiDeviceLaunch& deviceLaunch, const RendererExecutionConfig& executionConfig);
	~RendererExecutionContext() noexcept;

	RendererExecutionContext(const RendererExecutionContext&) = delete;
	RendererExecutionContext& operator=(const RendererExecutionContext&) = delete;

	void Execute(RenderThreadCommand command);
	void CompleteViewportCapture();
	ViewportPresentationSnapshot GetViewportPresentation() const;
	std::uint64_t GetShaderGeneration() const noexcept;

private:
	void Shutdown() noexcept;
	void ExecuteFrame(RenderFrameCommand& frame) noexcept;
	void ReloadShaders(RenderReloadShadersCommand& command) noexcept;

	Threading::OwnerThread m_owner{"RenderCoordinator renderer state"};
	std::unique_ptr<RenderDeviceServices> m_deviceServices;
	std::unique_ptr<RenderPassRuntimeCache> m_renderPassRuntimeCache;
	std::unique_ptr<FramePipeline> m_pipeline;
	enki::TaskScheduler* m_registeredFrameScheduler = nullptr;
	#if SPARKLE_WITH_EXTERNAL_CAPTURE
	RhiExternalCapture* m_externalCapture = nullptr;
	#endif
};
