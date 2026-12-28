// The frame's render passes, in the order they run.

#include "Frame/FramePipeline.h"

#include "FrameGraph/FrameGraph.h"
#include "Passes/GBuffer/GBufferPasses.h"
#include "Passes/Lighting/Denoising/LightingDenoisingPasses.h"
#include "Passes/Lighting/LightingComposite.h"
#include "Passes/Lighting/Restir/Direct/RestirDirectLightingPasses.h"
#include "Passes/Lighting/Restir/Indirect/RestirIndirectLightingPasses.h"
#include "Passes/Lighting/Sky/Sky.h"
#include "Passes/PostProcessing/Exposure/ExposureAdaptation.h"
#include "Passes/PostProcessing/Upscaling/UpscalingPasses.h"
#include "Passes/Presentation/Display/BackBufferCopy.h"
#include "Passes/Presentation/Display/OutputEncoding.h"
#include "Passes/Presentation/Display/ToneMapping.h"
#include "Passes/Presentation/PresentationPolicy.h"
#include "Passes/RayTracing/RayTracingScenePass.h"
#include "Passes/RenderFrame.h"
#include "Passes/SceneGraphResources.h"
#include "Passes/Transparency/TransparencyPass.h"
#include "Passes/Visualization/SceneVisualizationPasses.h"

void FramePipeline::AddFramePasses(FrameGraph& graph, const RenderFrame& frame)
{
	const RenderViewportExtent sceneExtent = frame.View.RenderExtent;
	RayTracingScene& rayTracingScene = m_scene.GetRayTracingScene();
	const SceneGraphResources scene = RegisterSceneResources(graph, frame);
	AddRayTracingScenePass(graph, frame, rayTracingScene, scene.Tlas);

	// The real-time path tracer: surfaces, then the light reaching them, composed into the lit scene color, covered by
	// what is transparent and denoised.
	const GBufferTextures gbuffer = AddGBufferPasses(graph, frame, m_gpuMeshCache, rayTracingScene, scene);
	const DirectLightingTextures directLighting = AddRestirDirectLightingPasses(graph, frame, rayTracingScene, scene, gbuffer);
	const IndirectLightingTextures indirectLighting = AddRestirIndirectLightingPasses(graph, frame, scene, gbuffer);
	const FrameGraphTextureHandle sceneColor = AddLightingCompositePass(graph, sceneExtent, gbuffer, directLighting, indirectLighting);
	AddSkyPass(graph, frame, scene, gbuffer.SceneDepth, sceneColor);
	const FrameGraphTextureHandle opaqueSceneColor = AddTransparencyPass(graph, frame, m_gpuMeshCache, scene, gbuffer, sceneColor);

	const LitSceneColor noisyColor{.Texture = sceneColor, .Extent = sceneExtent, .JitterNdc = frame.View.TemporalUniform.CurrentJitterNdc};
	const LitSceneColor litColor = AddLightingDenoisingPasses(graph, frame, noisyColor, opaqueSceneColor, gbuffer, indirectLighting);

	// Post-processing: the exposure the image is shown with, then the output resolution.
	const FrameGraphTextureHandle exposure = AddExposureAdaptationPass(graph, frame, litColor);
	AddSceneVisualizationPasses(graph, frame, gbuffer, directLighting, indirectLighting, litColor.Texture);
	const FrameGraphTextureHandle upscaledColor = AddUpscalingPasses(graph, frame, litColor, gbuffer, exposure);

	// Presentation: a debug view mode's values are display-referred already.
	const RenderViewportExtent outputExtent = frame.View.OutputExtent;
	const bool bToneMapped = IsSceneColorHdr(frame.View.ViewMode);
	const FrameGraphTextureHandle displayLinearColor = bToneMapped ? AddToneMappingPass(graph, outputExtent, upscaledColor, exposure) : upscaledColor;
	const FrameGraphTextureHandle finalColor = AddOutputEncodingPass(graph, outputExtent, displayLinearColor);
	graph.QueueTextureExtraction(finalColor, &m_viewportProducts.FinalColorLdr);
	const bool bPresentsToBackBuffer = m_viewport.PresentsToBackBuffer();
	if (bPresentsToBackBuffer)
	{
		AddBackBufferCopyPass(graph, finalColor, outputExtent);
	}

	m_viewportProducts.Generation = m_viewport.GetRequest().Generation;
	m_viewportProducts.OutputExtent = outputExtent;
}
