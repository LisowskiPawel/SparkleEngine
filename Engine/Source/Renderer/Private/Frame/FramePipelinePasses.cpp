#include "Frame/FramePipeline.h"

#include "Frame/RenderFrame.h"
#include "Frame/RenderFrameGraphResources.h"
#include "Frame/RenderFrameGraphSettings.h"
#include "FrameGraph/FrameGraph.h"
#include "Passes/Lighting/RealTimePathTracerPasses.h"
#include "Passes/Lighting/Restir/Reconstruction/RestirRayReconstruction.h"
#include "Passes/PostProcessing/Exposure/ExposurePasses.h"
#include "Passes/Presentation/PresentationPasses.h"
#include "Passes/Presentation/PresentationPolicy.h"
#include "Passes/Presentation/Upscaling/SceneUpscalingPasses.h"
#include "Passes/Scene/RayTracingScenePass.h"
#include "Passes/Scene/SceneVisualizationPasses.h"
#include "Scene/RenderScene.h"
#include "Scene/RenderSceneFrameGraphBindings.h"
#include "View/RenderView.h"
#include "Viewport/ViewportFrameProducts.h"

ViewportFrameProducts FramePipeline::PrepareFrameGraph(const RenderFrame& frame)
{
	FrameGraph& graph = *m_frameGraph;
	graph.BeginFrame();
	RenderFrameGraphResources resources = CreateRenderFrameGraphResources(graph, m_frameGraphSettings);
	resources.ImportedScene = ImportRenderSceneResources(graph, frame.PreparedScene);

	RenderRayTracingScene& rayTracingScene = m_renderScene->GetRayTracingScene();
	AddRayTracingScenePass(graph, frame, rayTracingScene, resources);
	const FrameGraphTextureHandle resolvedSceneColor = AddSceneRenderingPasses(graph, frame, resources);
	const auto finalColor = AddPresentationPasses(graph, frame, m_frameGraphSettings, resolvedSceneColor, resources);
	graph.ExportTexture(finalColor);

	m_frameHistory = resources.History;
	return {.Generation = m_viewportRenderRequest.Generation, .OutputExtent = m_frameGraphSettings.OutputExtent, .FinalColorLdr = finalColor};
}

FrameGraphTextureHandle FramePipeline::AddSceneRenderingPasses(FrameGraph& graph, const RenderFrame& frame, RenderFrameGraphResources& resources)
{
	const RenderFrameGraphSettings& settings = m_frameGraphSettings;
	RenderRayTracingScene& rayTracingScene = m_renderScene->GetRayTracingScene();
	AddRealTimePathTracerPasses(graph, frame, settings, rayTracingScene, *m_gpuMeshCache, resources);

	AddExposurePasses(graph, frame, settings, resources);
	AddSceneVisualizationPasses(graph, frame, settings.RenderExtent, resources);
	const FrameGraphTextureHandle sceneColor = AddRestirRayReconstructionPass(graph, frame, settings.RenderExtent, *m_imageProviders, resources);
	const SceneUpscalingMethod upscalingMethod = ResolveSceneUpscalingMethod(frame.View.viewMode);
	return AddSceneUpscalingPass(graph, settings, upscalingMethod, sceneColor, *m_imageProviders, resources);
}
