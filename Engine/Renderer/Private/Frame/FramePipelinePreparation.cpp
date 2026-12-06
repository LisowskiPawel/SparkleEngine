#include "PCH.h"

#include "Frame/FramePipeline.h"

#include "Frame/RenderFrame.h"
#include "Meshes/GpuMeshCache.h"
#include "Passes/Lighting/ReferencePathTracer/ReferencePathTracerSession.h"
#include "Pipeline/RenderPassRuntimeCache.h"
#include "Providers/RendererImageProviderStack.h"
#include "RHI/Public/Device/RenderDeviceServices.h"
#include "RHI/Public/Device/RenderHardwareInterface.h"
#include "Resources/History/FrameHistory.h"
#include "Scene/Preparation/RenderScenePreparation.h"
#include "Scene/RayTracing/RenderRayTracingScene.h"
#include "Scene/RenderScene.h"
#include "Textures/TextureCache.h"
#include "View/RenderViewBuilder.h"
#include "View/RenderViewPreparation.h"
#include "View/RenderViewState.h"

void FramePipeline::UploadSceneAssets()
{
	RenderCommandList& graphicsCommandList = m_deviceServices.GetCurrentGraphicsCommandList();
	m_gpuMeshCache->UploadReadyMeshes(graphicsCommandList);
	m_textureCache->UpdateSceneTextures(m_deviceServices);
}

void FramePipeline::PrepareRenderingState(RenderFrame& frame)
{
	UpdateFrameHistory(*m_frameGraph, m_frameHistory, frame.View);
	m_restirLightingHistory.Update(*m_frameGraph, m_frameHistory, frame, *m_imageProviders);

	m_bFrameGraphExecutable = m_referencePathTracerSession->PrepareFrame(frame, m_viewportRenderRequest.RenderAction, m_viewportRenderRequest.RenderActionSequence);
	if (m_bFrameGraphExecutable)
	{
		m_imageProviders->SetupFrame(frame.View, frame.Identity);
	}
	frame.RayTracingBindings = m_renderScene->GetRayTracingScene().Prepare(frame.PreparedScene);
}

RenderFrame& FramePipeline::PrepareRenderFrame(const RenderViewInput& viewInput, std::chrono::duration<double> unscaledDelta)
{
	RenderFrame& frame = InitializeRenderFrame(unscaledDelta);
	m_renderScenePreparation->Execute(*m_renderScene, frame.PreparedScene);
	PrepareRenderView(frame, viewInput);
	frame.PreparedScene.gpuBindings = &m_renderScene->UpdateGpuScene(frame.PreparedScene, frame.View, frame.FrameInFlightIndex);
	return frame;
}

RenderFrame& FramePipeline::InitializeRenderFrame(std::chrono::duration<double> unscaledDelta)
{
	const std::uint32_t frameIndex = m_deviceServices.GetRenderHardwareInterface().GetCurrentFrameIndex();
	RenderFrame& frame = *m_renderFrames[frameIndex];

	frame.Identity = RenderFrameIdentity{
	    .FrameId = m_frameId,
	    .SceneGeneration = m_renderScene->GetSceneGeneration(),
	    .ShaderGeneration = m_renderPassRuntimeCache.GetShaderGeneration(),
	    .ShaderPublicationHash = m_renderPassRuntimeCache.GetShaderPublicationHash(),
	    .ImageProviderGeneration = m_imageProviders->GetGeneration()};

	frame.UnscaledDelta = unscaledDelta;
	frame.FrameInFlightIndex = frameIndex;
	return frame;
}

void FramePipeline::PrepareRenderView(RenderFrame& frame, const RenderViewInput& viewInput)
{
	BuildRenderView(
	    frame.View,
	    *m_renderViewState,
	    RenderViewBuildRequest{
	        .Input = viewInput,
	        .ViewportRequest = m_viewportRenderRequest,
	        .RenderExtent = m_frameGraphSettings.RenderExtent,
	        .OutputExtent = m_frameGraphSettings.OutputExtent,
	        .FrameId = frame.Identity.FrameId,
	        .SceneGeneration = frame.Identity.SceneGeneration,
	        .ShaderGeneration = frame.Identity.ShaderGeneration,
	        .ImageProviderGeneration = frame.Identity.ImageProviderGeneration,
	        .GraphTopologyGeneration = m_graphTopologyGeneration});

	m_renderViewPreparation->Prepare(frame.PreparedScene, frame.View);
}
