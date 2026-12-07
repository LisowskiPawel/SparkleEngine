#pragma once

#include "Frame/Graph/RenderFrameGraphResources.h"
#include "Frame/Graph/RenderFrameGraphSettings.h"
#include "Frame/Retirement/FrameExecutionRetirementQueue.h"
#include "Passes/Lighting/Restir/RestirLightingHistory.h"
#include "Providers/ImageProviderGraphKey.h"
#include "Renderer/Public/Settings/EngineRenderingRayTracingTypes.h"
#include "Viewport/ViewportCaptureCompletion.h"
#include "Viewport/ViewportContracts.h"
#include "Renderer/Public/UI/UiTextureHandle.h"

#include <chrono>
#include <cstdint>
#include <memory>
#include <utility>
#include <vector>

class UiFrameRenderer;
struct RenderFrame;
struct RenderFrameSubmission;
class FrameGraph;
class FrameGraphBuilder;
class RenderDeviceServices;
class GpuMeshCache;
class ReferencePathTracerSession;
class RendererExecutionContext;
class RendererHost;
class RendererImageProviderStack;
class RendererMemoryMonitor;
class RenderPassRuntimeCache;
class RenderScene;
class RenderScenePreparation;
class RenderViewPreparation;
class RenderViewState;
struct enkiTaskScheduler;
class TextureCache;
class ViewportCaptureService;
class Window;
struct RenderViewCameraData;
struct UiRenderPacket;
enum class RenderViewInvalidationReason : std::uint32_t;

class FramePipeline final
{
public:
	~FramePipeline() noexcept;

	FramePipeline(const FramePipeline&) = delete;
	FramePipeline& operator=(const FramePipeline&) = delete;
	FramePipeline(FramePipeline&&) = delete;
	FramePipeline& operator=(FramePipeline&&) = delete;

private:
	friend class RendererExecutionContext;
	friend class RendererHost;

	FramePipeline(
	    Window& window,
	    RenderDeviceServices& deviceServices,
	    RenderPassRuntimeCache& renderPassRuntimeCache,
	    RendererMemoryMonitor& memoryMonitor,
	    enkiTaskScheduler* io,
	    enkiTaskScheduler* cpu,
	    enkiTaskScheduler* frameScheduler,
	    bool bEnableUiRenderPackets);

	void SubmitViewportRenderRequest(ViewportRenderRequest request) noexcept { m_viewportRenderRequest = std::move(request); }

	void RequestResize(RenderViewportExtent extent, bool bMinimized) noexcept;

	std::uint64_t GetViewportRequestGeneration() const noexcept { return m_viewportRenderRequest.Generation; }

	const ViewportRenderProducts& GetViewportRenderProducts() const noexcept { return m_viewportRenderProducts; }

	UiTextureHandle GetViewportPresentationTexture() const noexcept;

	void OnRender(RenderFrameSubmission submission, std::chrono::duration<double> unscaledDelta, const UiRenderPacket& ui) noexcept;

	bool BeginViewportCapture(ViewportCaptureId id, const ViewportCaptureRequest& request) noexcept;
	std::vector<ViewportCaptureCompletion> TakeCompletedViewportCaptures();
	void InitializeRenderFrames();
	ViewportFrameProducts PrepareFrameGraph(const RenderFrame& frame);
	FrameGraphTextureHandle AddSceneRenderingPasses(FrameGraphBuilder& builder, const RenderFrame& frame, RenderFrameGraphResources& resources);
	void InitializeFrameGraph(const RenderFrameGraphSettings& settings) noexcept;
	void RefreshFrameExecution(const RenderFrameGraphSettings& settings) noexcept;
	void RebuildFrameExecutionAfterSwapChainDrain(const RenderFrameGraphSettings& settings) noexcept;
	void RetireFrameExecution() noexcept;
	bool ShouldOutputToBackBuffer() const noexcept;
	RenderViewportExtent ResolveOutputExtent() const noexcept;
	RenderFrameGraphSettings ResolveFrameGraphSettings() const noexcept;
	bool BeginFrame(RenderFrameSubmission& submission) noexcept;
	void PollFrameServices() noexcept;
	bool AcceptFrameSubmission(RenderFrameSubmission& submission) noexcept;
	void ApplyPendingResize() noexcept;
	void RefreshFrameResources() noexcept;
	bool BeginBackendFrame() noexcept;
	void PrepareFrame(const RenderViewCameraData& camera, std::chrono::duration<double> unscaledDelta);
	void UploadSceneAssets();
	void PrepareRenderingState(RenderFrame& frame);
	void ExecuteFrame();
	void SubmitAndPresent(const UiRenderPacket& packet) noexcept;
	void RecordFrameSubmission() noexcept;
	RenderFrame& PrepareRenderFrame(const RenderViewCameraData& camera, std::chrono::duration<double> unscaledDelta);
	RenderFrame& InitializeRenderFrame(std::chrono::duration<double> unscaledDelta);
	void PrepareRenderView(RenderFrame& frame, const RenderViewCameraData& camera);
	void InvalidateViewHistory(RenderViewInvalidationReason reason) noexcept;

	Window& m_window;
	RenderDeviceServices& m_deviceServices;
	RenderPassRuntimeCache& m_renderPassRuntimeCache;
	RendererMemoryMonitor& m_memoryMonitor;
	enkiTaskScheduler* m_frameScheduler = nullptr;
	std::unique_ptr<GpuMeshCache> m_gpuMeshCache;
	std::unique_ptr<TextureCache> m_textureCache;
	std::unique_ptr<RenderScenePreparation> m_renderScenePreparation;
	std::unique_ptr<RenderViewPreparation> m_renderViewPreparation;
	std::unique_ptr<RenderViewState> m_renderViewState;
	std::unique_ptr<RenderScene> m_renderScene;
	std::unique_ptr<RendererImageProviderStack> m_imageProviders;
	std::unique_ptr<FrameGraph> m_frameGraph;
	std::vector<std::unique_ptr<RenderFrame>> m_renderFrames;
	FrameExecutionRetirementQueue m_frameExecutionRetirementQueue;
	RenderFrameGraphSettings m_frameGraphSettings = {};
	GBufferAlgorithm m_builtGBufferAlgorithm = GBufferAlgorithm::Rasterized;
	std::uint64_t m_builtRayTracingGraphGeneration = 0u;
	std::uint64_t m_builtShaderGeneration = 0u;
	RenderViewportExtent m_windowExtent = {};
	ViewportRenderRequest m_viewportRenderRequest = {};
	ViewportRenderProducts m_viewportRenderProducts = {};
	FrameHistoryResourceLayout m_frameHistory = {};
	std::uint64_t m_frameId = 0u;
	std::uint64_t m_graphTopologyGeneration = 0u;
	std::unique_ptr<UiFrameRenderer> m_uiFrameRenderer;
	std::unique_ptr<ViewportCaptureService> m_viewportCaptureService;
	std::unique_ptr<ReferencePathTracerSession> m_referencePathTracerSession;
	RestirLightingHistory m_restirLightingHistory;
	bool m_bResizePending = false;
	bool m_bWindowMinimized = false;
	bool m_bFrameGraphExecutable = true;
	ImageProviderGraphKey m_imageProviderFrameGraphKey = {};
};
