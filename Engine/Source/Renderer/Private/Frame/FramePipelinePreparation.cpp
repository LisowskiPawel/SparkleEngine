// Gets the scene, the view and the temporal history ready for the frame's passes.

#include "Frame/FramePipeline.h"

#include "Passes/RenderFrame.h"
#include "Meshes/GpuMeshCache.h"
#include "Providers/RendererImageProviderStack.h"
#include "RHI/Public/Device/RhiDeviceResources.h"
#include "RHI/Public/Device/DynamicRhi.h"
#include "Passes/FrameHistory.h"
#include "Scene/Preparation/RenderScenePreparation.h"
#include "Scene/RayTracing/RayTracingScene.h"
#include "Scene/RenderScene.h"
#include "Textures/TextureCache.h"
#include "View/RenderViewBuilder.h"
#include "View/RenderViewPreparation.h"

void FramePipeline::UploadSceneAssets()
{
	RhiCommandList& graphicsCommandList = m_deviceResources.GetCurrentGraphicsCommandList();
	m_gpuMeshCache->UploadReadyMeshes(graphicsCommandList);
	m_textureCache->UpdateSceneTextures(m_deviceResources);
}

RenderFrame& FramePipeline::PrepareSceneAndView(const RenderViewCameraData& camera, std::chrono::duration<double> unscaledDelta)
{
	RenderFrame& frame = BeginRenderFrame(unscaledDelta);
	m_renderScenePreparation->Execute(*m_renderScene, frame.PreparedScene);
	PrepareRenderView(frame, camera);
	frame.PreparedScene.gpuBindings = &m_renderScene->UpdateGpuScene(frame.PreparedScene, frame.View.meshBatches.RasterInstanceSlots, frame.FrameInFlightIndex);
	frame.SceneTlas = m_renderScene->GetRayTracingScene().Prepare(frame.PreparedScene);
	return frame;
}

void FramePipeline::UpdateTemporalHistory(const RenderFrame& frame)
{
	UpdateFrameHistory(*m_frameGraph, m_frameHistory, frame.View);
	m_restirLightingHistory.Update(*m_frameGraph, m_frameHistory, frame, *m_imageProviders);
	m_imageProviders->SetupFrame(frame.View, frame.FrameId);
}

RenderFrame& FramePipeline::BeginRenderFrame(std::chrono::duration<double> unscaledDelta)
{
	const std::uint32_t frameIndex = m_deviceResources.GetDynamicRhi().GetCurrentFrameIndex();
	RenderFrame& frame = *m_renderFrames[frameIndex];

	frame.FrameId = m_frameId;
	frame.UnscaledDelta = unscaledDelta;
	frame.FrameInFlightIndex = frameIndex;
	return frame;
}

void FramePipeline::PrepareRenderView(RenderFrame& frame, const RenderViewCameraData& camera)
{
	BuildRenderView(
		frame.View,
		*m_renderViewState,
		RenderViewBuildRequest{
			.Camera = camera,
			.ViewportRequest = m_viewportRenderRequest,
			.RenderExtent = m_frameGraphSettings.RenderExtent,
			.OutputExtent = m_frameGraphSettings.OutputExtent,
			.FrameId = frame.FrameId,
			.bTemporalJitter = m_imageProviders->HasTemporalResolve(m_viewportRenderRequest.ViewMode)
		});

	m_renderViewPreparation->Prepare(frame.PreparedScene, frame.View);
}
