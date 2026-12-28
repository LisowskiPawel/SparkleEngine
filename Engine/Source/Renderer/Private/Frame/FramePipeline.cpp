// The render thread's frame: turns one submitted frame into a presented image.

#include "Frame/FramePipeline.h"

#include "Core/Public/Console/ConsoleVariableControl.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Diagnostics/Logger.h"
#include "FrameGraph/FrameGraph.h"
#include "FrameGraph/Pipeline/PipelineStateCache.h"
#include "GameFramework/Public/Rendering/RenderFrameSubmission.h"
#include "Passes/Lighting/Denoising/LightingDenoisingPasses.h"
#include "Passes/Lighting/Denoising/LightingDenoisingSettings.h"
#include "Passes/PostProcessing/Upscaling/UpscalingPasses.h"
#include "Passes/PostProcessing/Upscaling/UpscalingSettings.h"
#include "Passes/RenderFrame.h"
#include "Platform/Public/Threading/TaskLanes.h"
#include "Renderer/Public/UI/UiRenderPacket.h"
#include "RHI/Public/Device/DynamicRhi.h"
#include "RHI/Public/Device/RhiDeviceResources.h"

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_framePipelineLogger, "Renderer.Frame");

static void LogImageFeatures()
{
	const auto upscalerName = GetUpscalerName();
	const auto denoiserName = GetLightingDenoiserName();
	SPDLOG_LOGGER_INFO(g_framePipelineLogger, "Lighting denoiser: {}. Upscaler: {}.", denoiserName, upscalerName);
}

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
	LogImageFeatures();
}

FramePipeline::~FramePipeline() noexcept = default;

// Only a change of implementation retires GPU resources. Both selections are stable while a frame is being built.
ConsoleVariableControlResult FramePipeline::ApplyConsoleVariables(const ConsoleVariableControlRequest& request)
{
	const UpscalerKind previousUpscaler = GetUpscaler();
	const LightingDenoiserKind previousDenoiser = GetLightingDenoiser();
	const UpscalerQualityMode previousQuality = GetUpscalerQualityMode();
	ConsoleVariableControlResult result = ExecuteConsoleVariableControl(request);
	const bool bImplementationChanged = previousUpscaler != GetUpscaler() || previousDenoiser != GetLightingDenoiser();
	if (bImplementationChanged)
	{
		m_deviceResources.WaitForIdle();
		ReleaseUpscaler(previousUpscaler);
		ReleaseLightingDenoiser(previousDenoiser);
		LogImageFeatures();
	}

	const bool bResetHistory = bImplementationChanged || previousQuality != GetUpscalerQualityMode();
	if (bResetHistory)
	{
		m_viewport.InvalidateHistory();
	}

	return result;
}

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
	m_uiFrameRenderer.ReceiveTextures(ui.Textures);

	const bool bApplySceneUpdate = ApplySceneUpdate(submission);
	if (!bApplySceneUpdate)
	{
		return;
	}

	ResizeSwapChainIfRequested();

	const bool bAcquireFrameSlot = static_cast<bool>(AcquireFrameSlot());
	if (!bAcquireFrameSlot)
	{
		return;
	}

	UploadSceneAssets();
	const RenderFrame& frame = BuildSceneAndView(submission.Camera, unscaledDelta);
	RunFrameGraph(frame);
	PresentFrame(ui.Draw);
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
	const bool bFrameIdAtOrBelowLimit = submission.FrameId <= m_frameId;
	if (bFrameIdAtOrBelowLimit)
	{
		return false;
	}

	const bool bSceneReset = submission.Scene.Structural.bResetScene;
	const bool bApply = m_scene.Apply(std::move(submission.Scene));
	if (!bApply)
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
	const bool bBeginFrame = m_deviceResources.BeginFrame(m_frameId);
	if (!bBeginFrame)
	{
		m_viewportProducts = ViewportFrameProducts{.Generation = m_viewportProducts.Generation};
		return false;
	}

	m_uiFrameRenderer.BeginFrame();
	return true;
}

void FramePipeline::UploadSceneAssets()
{
	auto& currentGraphicsCommandList = m_deviceResources.GetCurrentGraphicsCommandList();
	m_gpuMeshCache.UploadReadyMeshes(currentGraphicsCommandList);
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
	auto& presentationService = dynamicRhi.GetPresentationService();
	m_viewport.BuildView(frame, camera, presentationService);

	const bool bResetHistory = frame.View.TemporalUniform.HistoryValid == 0u;
	if (bResetHistory)
	{
		m_gbufferHistory = {};
		m_restirHistory = {};
		m_exposureHistory.reset();
	}

	GatherLights(m_scene.GetLights(), m_lightRows);
	DiscardRestirHistoryOfChangedLighting(m_restirHistory, m_lightRows, frame.Scene.Sky.bEnabled);

	const RenderGeometry& geometry = frame.Scene.Geometry;
	frame.Scene.GpuBuffers = m_scene.GetGpuScene().Update(geometry, m_lightRows, frame.View.MeshBatches.RasterInstanceSlots, frameIndex);
	frame.Scene.Tlas = m_scene.GetRayTracingScene().Prepare(geometry.MeshInstances.size());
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
		const char* reason = error.what();
		Diagnostics::Fatal(g_framePipelineLogger, __FILE__, __LINE__, reason);
	}
}

void FramePipeline::PresentFrame(const UiDrawData& draw) noexcept
{
	const auto finalColorLdrPointer = m_viewportProducts.FinalColorLdr.get();
	m_uiFrameRenderer.Render(draw, finalColorLdrPointer);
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
