#include "Frame/FramePipeline.h"
#include "Frame/RenderFrame.h"
#include "Frame/Graph/RenderFrameGraphSettings.h"
#include "View/RenderView.h"
#include "Frame/Graph/RenderFrameGraphResources.h"
#include "Passes/Lighting/RealTimePathTracerPasses.h"
#include "Passes/PostProcessing/Exposure/ExposurePasses.h"
#include "Passes/Presentation/Upscaling/SceneUpscalingPasses.h"
#include "Passes/Lighting/Restir/Reconstruction/RestirRayReconstruction.h"
#include "Passes/Scene/SceneVisualizationPasses.h"
#include "Passes/Presentation/PresentationPolicy.h"
#include "Scene/RenderScene.h"

FrameGraphTextureHandle FramePipeline::AddSceneRenderingPasses(FrameGraph& graph, const RenderFrame& frame, RenderFrameGraphResources& resources)
{
	const RenderFrameGraphSettings& settings = m_frameGraphSettings;
	AddRealTimePathTracerPasses(graph, frame, settings, m_renderScene->GetRayTracingScene(), *m_gpuMeshCache, resources);

	AddExposurePasses(graph, frame, settings, resources);
	AddSceneVisualizationPasses(graph, frame, settings.RenderExtent, resources);
	const FrameGraphTextureHandle sceneColor = AddRestirRayReconstructionPass(graph, frame, settings.RenderExtent, *m_imageProviders, resources);
	return AddSceneUpscalingPass(graph, settings, ResolveSceneUpscalingMethod(frame.View.viewMode), sceneColor, *m_imageProviders, resources);
}
