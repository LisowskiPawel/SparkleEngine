#pragma once

#include "Concurrency/Control/RendererExecutionControl.h"
#include "Core/Public/Threading/ThreadOwnership.h"
#include "Viewport/ViewportCaptureCompletion.h"
#include "Renderer/Public/UI/UiTextureHandle.h"

#include <cstdint>
#include <memory>
#include <vector>

namespace enki
{
	class TaskScheduler;
}

class FramePipeline;
class RenderCoordinator;
class RendererHost;
class Window;
struct RhiDeviceLaunch;
struct RendererExecutionConfig;
struct RenderExecutionRequest;
class RhiExternalCapture;
struct ViewportFrameProducts;

class RendererExecutionContext final
{
public:
	RendererExecutionContext(Window& window, const RhiDeviceLaunch& deviceLaunch, const RendererExecutionConfig& executionConfig);
	~RendererExecutionContext() noexcept;

private:
	friend class RenderCoordinator;

	void ExecuteFrame(RenderExecutionRequest request) noexcept;
	void ExecuteControl(RendererExecutionControl control) noexcept;

	const ViewportFrameProducts& GetViewportFrameProducts() const noexcept;
	UiTextureHandle GetViewportPresentationTexture() const noexcept;
	std::vector<ViewportCaptureCompletion> TakeCompletedViewportCaptures();
	std::uint64_t GetShaderGeneration() const noexcept;
	void CompleteShaderReload(const RenderReloadShadersCommand& command) noexcept;
	void CompleteMemoryDiagnostics(const RenderMemoryDiagnosticsCommand& command);

	Threading::OwnerThread m_owner{"RenderCoordinator renderer state"};
	std::unique_ptr<RendererHost> m_rendererHost;
	std::unique_ptr<FramePipeline> m_pipeline;
	enki::TaskScheduler* m_externalFrameScheduler = nullptr;
	#if SPARKLE_WITH_EXTERNAL_CAPTURE
	RhiExternalCapture* m_externalCapture = nullptr;
	#endif
};
