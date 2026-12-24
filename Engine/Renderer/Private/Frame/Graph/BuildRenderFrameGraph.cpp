#include "Frame/FramePipeline.h"
#include "Frame/RenderFrame.h"

#include "Frame/Graph/RenderFrameGraphResources.h"
#include "FrameGraph/FrameGraph.h"
#include "Passes/Presentation/PresentationPasses.h"
#include "Passes/Scene/RayTracingScenePass.h"
#include "Scene/RenderScene.h"
#include "Scene/RenderSceneFrameGraphBindings.h"
#include "Viewport/ViewportFrameProducts.h"

ViewportFrameProducts FramePipeline::PrepareFrameGraph(const RenderFrame& frame)
{
	FrameGraph& graph = *m_frameGraph;
	graph.BeginFrame();
	RenderFrameGraphResources resources = CreateRenderFrameGraphResources(graph, m_frameGraphSettings);
	resources.ImportedScene = ImportRenderSceneResources(graph, frame.PreparedScene);
	AddRayTracingScenePass(graph, frame, m_renderScene->GetRayTracingScene(), resources);
	const FrameGraphTextureHandle resolvedSceneColor = AddSceneRenderingPasses(graph, frame, resources);
	const auto finalColor = AddPresentationPasses(graph, frame, m_frameGraphSettings, resolvedSceneColor, resources);
	graph.ExportTexture(finalColor);

	m_frameHistory = resources.History;
	return {.Generation = m_viewportRenderRequest.Generation, .OutputExtent = m_frameGraphSettings.OutputExtent, .FinalColorLdr = finalColor};
}
