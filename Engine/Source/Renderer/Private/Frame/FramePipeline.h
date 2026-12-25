// The render thread's frame: turns one submitted frame into a presented image.

#pragma once

#include "Passes/RenderFrameGraphResources.h"
#include "Passes/RenderFrameGraphSettings.h"
#include "Frame/FrameExecutionRetirementQueue.h"
#include "Passes/Lighting/Restir/RestirLightingHistory.h"
#include "Providers/ImageProviderGraphKey.h"
#include "Renderer/Public/Settings/EngineRenderingRayTracingTypes.h"
#include "RHI/Public/Capture/RhiCaptureService.h"

#include <future>
#include "Renderer/Public/Viewport/ViewportContracts.h"
#include "Viewport/ViewportFrameProducts.h"
#include "Renderer/Public/UI/UiTextureHandle.h"

#include <chrono>
#include <cstdint>
#include <memory>
#include <optional>
#include <utility>
#include <vector>

class UiFrameRenderer;
struct RenderFrame;
struct RenderFrameSubmission;
class FrameGraph;
class RhiDeviceResources;
class GpuMeshCache;
class RendererImageProviderStack;
class PipelineStateCache;
class RenderScene;
class RenderScenePreparation;
class RenderViewPreparation;
class RenderViewState;

namespace enki
{
	class TaskScheduler;
}

class TaskLanes;
class TextureCache;
class ViewportCaptureService;
struct RenderViewCameraData;
struct UiRenderPacket;

class FramePipeline final
{
public:
	FramePipeline(RhiDeviceResources& deviceResources, PipelineStateCache& pipelineStateCache, const TaskLanes& tasks, bool bEnableUiRenderPackets);
	~FramePipeline() noexcept;

	FramePipeline(const FramePipeline&) = delete;
	FramePipeline& operator=(const FramePipeline&) = delete;
	FramePipeline(FramePipeline&&) = delete;
	FramePipeline& operator=(FramePipeline&&) = delete;

	void SubmitViewportRenderRequest(ViewportRenderRequest request) noexcept { m_viewportRenderRequest = std::move(request); }

	void RequestResize(RenderViewportExtent extent, bool bMinimized) noexcept;

	std::uint64_t GetViewportRequestGeneration() const noexcept { return m_viewportRenderRequest.Generation; }

	const ViewportFrameProducts& GetViewportFrameProducts() const noexcept { return m_viewportRenderProducts; }

	UiTextureHandle GetViewportPresentationTexture() const noexcept;

	void OnRender(RenderFrameSubmission submission, std::chrono::duration<double> unscaledDelta, const UiRenderPacket& ui) noexcept;

	void BeginViewportCapture(std::promise<RhiCaptureReadback> completion);
	void CompleteViewportCapture();

private:
	void SettleCompletedGpuWork() noexcept;
	bool AcceptFrameSubmission(RenderFrameSubmission& submission) noexcept;
	void ApplyPendingResize() noexcept;
	bool BeginBackendFrame() noexcept;
	void ReplaceFrameGraphIfChanged() noexcept;
	void UploadSceneAssets();
	RenderFrame& PrepareSceneAndView(const RenderViewCameraData& camera, std::chrono::duration<double> unscaledDelta);
	void UpdateTemporalHistory(const RenderFrame& frame);
	ViewportFrameProducts AddFramePasses(const RenderFrame& frame);
	void SubmitAndPresent(const UiRenderPacket& packet) noexcept;

	void AllocateRenderFrames();
	RenderFrame& BeginRenderFrame(std::chrono::duration<double> unscaledDelta);
	void PrepareRenderView(RenderFrame& frame, const RenderViewCameraData& camera);
	FrameGraphTextureHandle AddSceneResolvePass(FrameGraph& graph, const RenderFrame& frame, RenderFrameGraphResources& resources);
	bool ShouldOutputToBackBuffer() const noexcept;
	RenderViewportExtent ResolveOutputExtent() const noexcept;
	RenderFrameGraphSettings ResolveFrameGraphSettings() const noexcept;
	bool HasFrameGraphInputChanged(const RenderFrameGraphSettings& settings) const noexcept;
	void CreateFrameGraph(const RenderFrameGraphSettings& settings) noexcept;
	void ReplaceFrameGraph(const RenderFrameGraphSettings& settings) noexcept;
	void InvalidateViewHistory() noexcept;

	RhiDeviceResources& m_deviceResources;
	PipelineStateCache& m_pipelineStateCache;
	enki::TaskScheduler* m_frameScheduler = nullptr;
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
	std::uint64_t m_builtRayTracingRevision = 0u;
	std::uint64_t m_builtShaderGeneration = 0u;
	// Resize commands coalesce until the next frame; an invalid extent is a window that cannot be presented to.
	std::optional<RenderViewportExtent> m_pendingResize;
	ViewportRenderRequest m_viewportRenderRequest = {};
	ViewportFrameProducts m_viewportRenderProducts = {};
	FrameHistoryResourceLayout m_frameHistory = {};
	std::uint64_t m_frameId = 0u;
	std::unique_ptr<UiFrameRenderer> m_uiFrameRenderer;
	std::unique_ptr<ViewportCaptureService> m_viewportCaptureService;
	RestirLightingHistory m_restirLightingHistory;
	ImageProviderGraphKey m_imageProviderFrameGraphKey = {};
};
