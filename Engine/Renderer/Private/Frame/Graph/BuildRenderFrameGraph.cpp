#include "Frame/FramePipeline.h"
#include "Frame/RenderFrame.h"

#include "Frame/Graph/RenderFrameGraphResources.h"
#include "FrameGraph/Builder/FrameGraphBuilder.h"
#include "Passes/Presentation/PresentationPasses.h"
#include "Passes/Scene/RayTracingScenePass.h"
#include "Scene/RenderScene.h"
#include "Scene/RenderSceneFrameGraphBindings.h"
#include "Frame/Graph/ViewportFrameProductExports.h"
#include "Viewport/ViewportFrameProducts.h"

ViewportFrameProducts FramePipeline::PrepareFrameGraph(const RenderFrame& frame)
{
	m_frameGraph->BeginFrame();
	FrameGraphBuilder builder(*m_frameGraph, m_renderPassRuntimeCache);
	RenderFrameGraphResources resources = CreateRenderFrameGraphResources(builder, m_frameGraphSettings);
	AddRayTracingScenePass(builder, frame, m_renderScene->GetRayTracingScene(), resources);
	const FrameGraphTextureHandle resolvedSceneColor = AddSceneRenderingPasses(builder, frame, resources);
	const FrameGraphTextureHandle finalColor = AddPresentationPasses(builder, frame, m_frameGraphSettings, resolvedSceneColor, resources);
	ViewportFrameProducts products{
		.Generation = m_viewportRenderRequest.Generation,
		.RenderExtent = m_frameGraphSettings.RenderExtent,
		.OutputExtent = m_frameGraphSettings.OutputExtent,
		.FinalColorLdr = finalColor,
		.SceneDepth = resources.Transient.Scene.SceneDepth,
		.Normals = resources.Transient.GBuffer.WorldNormal,
		.Radiance = resources.Transient.Scene.SceneColor
	};
	ExportViewportFrameProducts(builder, m_frameGraphSettings.RequestedOutputs, products);

	m_frameHistory = resources.History;
	BindRenderSceneFrameGraphResources(*m_frameGraph, resources, frame.PreparedScene, frame.RayTracingBindings);
	return products;
}
