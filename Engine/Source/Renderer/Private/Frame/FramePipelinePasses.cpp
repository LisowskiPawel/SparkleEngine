// The frame's render passes, in the order they run.

#include "Frame/FramePipeline.h"

#include "Passes/RenderFrame.h"
#include "Passes/RenderFrameGraphResources.h"
#include "Passes/RenderFrameGraphSettings.h"
#include "FrameGraph/FrameGraph.h"
#include "Passes/Lighting/RealTimePathTracerPasses.h"
#include "Passes/Lighting/Restir/Reconstruction/RestirRayReconstruction.h"
#include "Passes/PostProcessing/Exposure/ExposurePasses.h"
#include "Passes/Presentation/PresentationPasses.h"
#include "Passes/Presentation/PresentationPolicy.h"
#include "Passes/Presentation/Upscaling/SceneUpscalingPasses.h"
#include "Passes/RayTracing/RayTracingScenePass.h"
#include "Passes/Visualization/SceneVisualizationPasses.h"
#include "Providers/RayReconstructionSettings.h"
#include "Scene/RenderScene.h"
#include "Passes/RenderSceneFrameGraphBindings.h"
#include "View/RenderView.h"
#include "Viewport/ViewportFrameProducts.h"

ViewportFrameProducts FramePipeline::AddFramePasses(const RenderFrame& frame)
{
	FrameGraph& graph = *m_frameGraph;
	graph.BeginFrame();
	RenderFrameGraphResources resources = CreateRenderFrameGraphResources(graph, m_frameGraphSettings);
	resources.ImportedScene = ImportRenderSceneResources(graph, frame.PreparedScene);

	RayTracingScene& rayTracingScene = m_renderScene->GetRayTracingScene();
	AddRayTracingScenePass(graph, frame, rayTracingScene, resources);
	AddRealTimePathTracerPasses(graph, frame, m_frameGraphSettings, rayTracingScene, *m_gpuMeshCache, resources);
	AddExposurePasses(graph, frame, m_frameGraphSettings, resources);
	AddSceneVisualizationPasses(graph, frame, m_frameGraphSettings.RenderExtent, resources);
	const FrameGraphTextureHandle resolvedSceneColor = AddSceneResolvePass(graph, frame, resources);
	const FrameGraphTextureHandle finalColor = AddPresentationPasses(graph, frame, m_frameGraphSettings, resolvedSceneColor, resources);
	graph.ExportTexture(finalColor);

	m_frameHistory = resources.History;
	return {.Generation = m_viewportRenderRequest.Generation, .OutputExtent = m_frameGraphSettings.OutputExtent, .FinalColorLdr = finalColor};
}

FrameGraphTextureHandle FramePipeline::AddSceneResolvePass(FrameGraph& graph, const RenderFrame& frame, RenderFrameGraphResources& resources)
{
	if (ShouldUseRayReconstruction(frame.View.viewMode))
	{
		return AddRestirRayReconstructionPass(graph, m_frameGraphSettings, *m_imageProviders, resources);
	}

	const SceneUpscalingMethod upscalingMethod = ResolveSceneUpscalingMethod(frame.View.viewMode);
	return AddSceneUpscalingPass(graph, m_frameGraphSettings, upscalingMethod, resources.Transient.Scene.SceneColor, *m_imageProviders, resources);
}
