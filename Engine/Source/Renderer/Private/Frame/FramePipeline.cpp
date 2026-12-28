// The render thread's frame: turns one submitted frame into a presented image.

#include "Frame/FramePipeline.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Diagnostics/Logger.h"
#include "FrameGraph/FrameGraph.h"
#include "FrameGraph/Pipeline/PipelineStateCache.h"
#include "GameFramework/Public/Rendering/RenderFrameSubmission.h"
#include "Passes/RenderFrame.h"
#include "Platform/Public/Threading/TaskLanes.h"
#include "RHI/Public/Device/DynamicRhi.h"
#include "RHI/Public/Device/RhiDeviceResources.h"

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_framePipelineLogger, "Renderer.Frame");

FramePipeline::FramePipeline(RhiDeviceResources& deviceResources, PipelineStateCache& pipelineStateCache, const TaskLanes& tasks, bool bEnableUiRenderPackets) :
	m_deviceResources(deviceResources),
	m_pipelineStateCache(pipelineStateCache),
	m_tasks(tasks),
	m_gpuMeshCache(deviceResources.GetDynamicRhi(), deviceResources, tasks),
	m_textureCache(deviceResources.GetDynamicRhi(), deviceResources, tasks),
	m_sceneFrameBuilder(tasks, m_gpuMeshCache, m_textureCache),
	m_scene(m_gpuMeshCache, m_textureCache, deviceResources.GetDynamicRhi()),
	m_viewport(tasks),
	m_transientResourcePool(deviceResources.GetDynamicRhi()),
	m_frames(deviceResources.GetDynamicRhi().GetCapabilities().MaximumFramesInFlight),
	m_uiFrameRenderer(deviceResources, bEnableUiRenderPackets),
	m_viewportCaptureService(deviceResources)
{
}

FramePipeline::~FramePipeline() noexcept = default;

void FramePipeline::BeginViewportCapture(std::promise<RhiTextureReadbackResult> completion)
{
	m_viewportCaptureService.BeginCapture(std::move(completion), m_viewportProducts, m_frameId);
}

void FramePipeline::CompleteViewportCapture()
{
	m_viewportCaptureService.CompleteCapture();
}

void FramePipeline::Render(RenderFrameSubmission submission, std::chrono::duration<double> unscaledDelta, const UiRenderPacket& ui) noexcept
{
	SettleCompletedGpuWork();
	m_uiFrameRenderer.ReceiveTextures(ui);
	if (!ApplySceneUpdate(submission))
	{
		return;
	}
	ResizeSwapChainIfRequested();
	if (!AcquireFrameSlot())
	{
		return;
	}

	m_viewport.UpdateImageFeatures(m_deviceResources);
	UploadSceneAssets();
	const RenderFrame& frame = BuildSceneAndView(submission.Camera, unscaledDelta);
	RunFrameGraph(frame);
	PresentFrame(ui);
	RetireFrame();
}

void FramePipeline::SettleCompletedGpuWork() noexcept
{
	m_pipelineStateCache.PollRetiredGenerations();
	m_textureCache.PollResidency();
	m_gpuMeshCache.PollResidency();
	m_scene.RequestPendingGpuMeshes();
}

bool FramePipeline::ApplySceneUpdate(RenderFrameSubmission& submission) noexcept
{
	if (submission.FrameId <= m_frameId)
	{
		return false;
	}

	const bool bSceneReset = submission.Scene.Structural.bResetScene;
	if (!m_scene.Apply(std::move(submission.Scene)))
	{
		return false;
	}

	m_frameId = submission.FrameId;
	if (bSceneReset)
	{
		m_viewport.InvalidateHistory();
	}
	return true;
}

void FramePipeline::ResizeSwapChainIfRequested() noexcept
{
	if (m_bSwapChainResizeRequested)
	{
		m_bSwapChainResizeRequested = false;
		m_viewport.InvalidateHistory();
		m_deviceResources.ResizeSwapChain();
	}
}

bool FramePipeline::AcquireFrameSlot() noexcept
{
	if (!m_deviceResources.BeginFrame(m_frameId))
	{
		m_viewportProducts = ViewportFrameProducts{.Generation = m_viewportProducts.Generation};
		return false;
	}

	m_uiFrameRenderer.BeginFrame();
	return true;
}

void FramePipeline::UploadSceneAssets()
{
	m_gpuMeshCache.UploadReadyMeshes(m_deviceResources.GetCurrentGraphicsCommandList());
	m_textureCache.UpdateSceneTextures(m_deviceResources);
}

RenderFrame& FramePipeline::BuildSceneAndView(const RenderViewCameraData& camera, std::chrono::duration<double> unscaledDelta)
{
	DynamicRhi& dynamicRhi = m_deviceResources.GetDynamicRhi();
	const std::uint32_t frameIndex = m_deviceResources.GetCurrentFrameIndex();
	RenderFrame& frame = m_frames[frameIndex];
	frame.FrameId = m_frameId;
	frame.UnscaledDelta = unscaledDelta;

	m_sceneFrameBuilder.Build(m_scene, frame.Scene);
	m_viewport.BuildView(frame, camera, dynamicRhi.GetPresentationService());
	frame.Scene.GpuBuffers = m_scene.GetGpuScene().Update(frame.Scene, frame.View.meshBatches.RasterInstanceSlots, frameIndex);
	frame.SceneTlas = m_scene.GetRayTracingScene().Prepare(frame.Scene);
	return frame;
}

// A frame whose passes cannot be built or recorded leaves the GPU without a defined next step, so it ends the program with the reason.
void FramePipeline::RunFrameGraph(const RenderFrame& frame) noexcept
{
	try
	{
		FrameGraph graph(m_deviceResources.GetDynamicRhi(), m_pipelineStateCache, m_transientResourcePool);
		AddFramePasses(graph, frame);
		graph.Execute(m_deviceResources, m_tasks);
	}
	catch (const Diagnostics::Error& error)
	{
		Diagnostics::Fatal(g_framePipelineLogger, __FILE__, __LINE__, error.what());
	}
}

void FramePipeline::PresentFrame(const UiRenderPacket& ui) noexcept
{
	m_uiFrameRenderer.Render(ui, m_viewportProducts.FinalColorLdr.get());
	m_deviceResources.SubmitFrame(m_frameId);
}

// Uploads recorded this frame are resident once the frame's graphics submission completes.
void FramePipeline::RetireFrame() noexcept
{
	const RhiSubmissionToken graphicsToken = m_deviceResources.GetLastSubmittedToken(RhiQueueType::Graphics);
	m_textureCache.RecordUploadSubmission(graphicsToken);
	m_gpuMeshCache.RecordUploadSubmission(graphicsToken);
	m_transientResourcePool.ReleaseUnused();
	m_deviceResources.AdvanceFrameInFlight();
}
