// The render thread's frame: turns one submitted frame into a presented image.

#pragma once

#include "Frame/FrameViewport.h"
#include "FrameGraph/Resources/TransientResourcePool.h"
#include "Meshes/GpuMeshCache.h"
#include "Passes/GBuffer/GBufferResources.h"
#include "Passes/Lighting/Restir/RestirReservoirResources.h"
#include "RHI/Public/Readback/RhiReadbackService.h"
#include "Scene/Frame/RenderSceneFrameBuilder.h"
#include "Scene/Frame/RenderSceneFrameLights.h"
#include "Scene/RenderScene.h"
#include "Textures/TextureCache.h"
#include "UI/UiFrameRenderer.h"
#include "Viewport/ViewportCaptureService.h"
#include "Viewport/ViewportFrameProducts.h"

#include <chrono>
#include <cstdint>
#include <future>
#include <utility>
#include <vector>

class FrameGraph;
class PipelineStateCache;
class RhiDeviceResources;
class TaskLanes;
struct ConsoleVariableControlRequest;
struct ConsoleVariableControlResult;
struct RenderFrame;
struct RenderFrameSubmission;
struct RenderViewCameraData;
struct UiDrawData;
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

	void SubmitViewportRenderRequest(ViewportRenderRequest request) noexcept { m_viewport.SubmitRequest(std::move(request)); }

	// The window changed size or visibility; the swap chain follows it before the next frame renders.
	void RequestSwapChainResize() noexcept { m_bSwapChainResizeRequested = true; }

	std::uint64_t GetViewportRequestGeneration() const noexcept
	{
		const std::uint64_t viewportRequestGeneration = m_viewport.GetRequest().Generation;
		return viewportRequestGeneration;
	}

	const ViewportFrameProducts& GetViewportFrameProducts() const noexcept { return m_viewportProducts; }

	void Render(RenderFrameSubmission submission, std::chrono::duration<double> unscaledDelta, const UiRenderPacket& ui) noexcept;

	ConsoleVariableControlResult ApplyConsoleVariables(const ConsoleVariableControlRequest& request);
	void BeginViewportCapture(std::promise<RhiTextureReadbackResult> completion);
	void CompleteViewportCapture();

private:
	void SettleCompletedGpuWork() noexcept;
	bool ApplySceneUpdate(RenderFrameSubmission& submission) noexcept;
	void ResizeSwapChainIfRequested() noexcept;

	bool AcquireFrameSlot() noexcept;
	void UploadSceneAssets();
	RenderFrame& BuildSceneAndView(const RenderViewCameraData& camera, std::chrono::duration<double> unscaledDelta);

	void RunFrameGraph(const RenderFrame& frame) noexcept;
	void AddFramePasses(FrameGraph& graph, const RenderFrame& frame);

	void PresentFrame(const UiDrawData& draw) noexcept;
	void RetireFrame() noexcept;

	RhiDeviceResources& m_deviceResources;
	PipelineStateCache& m_pipelineStateCache;
	const TaskLanes& m_tasks;
	GpuMeshCache m_gpuMeshCache;
	TextureCache m_textureCache;
	RenderSceneFrameBuilder m_sceneFrameBuilder;
	RenderLightRows m_lightRows;
	RenderScene m_scene;
	FrameViewport m_viewport;

	// Textures and buffers the frames' graphs create; they return here when their frame or their history lets go.
	TransientResourcePool m_transientResourcePool;
	// These survive frame-slot reuse. Only the owning pass receives its extraction target.
	GBufferHistory m_gbufferHistory;
	RestirLightingHistory m_restirHistory;
	PooledResourceRef m_exposureHistory;

	// One per frame in flight: what a frame references stays alive until the GPU has finished the frame that used the slot before.
	std::vector<RenderFrame> m_frames;
	bool m_bSwapChainResizeRequested = false;
	ViewportFrameProducts m_viewportProducts = {};
	std::uint64_t m_frameId = 0u;
	UiFrameRenderer m_uiFrameRenderer;
	ViewportCaptureService m_viewportCaptureService;
};
