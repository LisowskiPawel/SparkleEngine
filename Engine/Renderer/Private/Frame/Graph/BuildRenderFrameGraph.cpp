#include "../../PCH.h"
#include "Frame/FramePipeline.h"
#include "Frame/RenderFrame.h"

#include "Frame/Graph/RenderFrameGraphResources.h"
#include "FrameGraph/Builder/FrameGraphBuilder.h"
#include "Passes/Presentation/PresentationPasses.h"
#include "Passes/Scene/RayTracingScenePass.h"
#include "Scene/RenderScene.h"
#include "Scene/RenderSceneFrameGraphBindings.h"
#include "Viewport/ViewportFrameProducts.h"

ViewportFrameProducts FramePipeline::PrepareFrameGraph(const RenderFrame& frame)
{
	m_frameGraph->BeginFrame();
	FrameGraphBuilder builder(*m_frameGraph, m_renderPassRuntimeCache);
	RenderFrameGraphResources resources = CreateRenderFrameGraphResources(builder, m_frameGraphSettings);
	AddRayTracingScenePass(builder, frame, m_renderScene->GetRayTracingScene(), resources);
	const FrameGraphTextureHandle resolvedSceneColor = AddSceneRenderingPasses(builder, frame, resources);
	const auto finalColor = AddPresentationPasses(builder, frame, m_frameGraphSettings, resolvedSceneColor, resources);
	if (finalColor.IsValid())
	{
		builder.ExportTexture(finalColor, "Viewport.FinalColorLdr");
	}

	m_frameHistory = resources.History;
	BindRenderSceneFrameGraphResources(*m_frameGraph, resources, frame.PreparedScene, frame.RayTracingBindings);
	return {
	    .Generation = m_viewportRenderRequest.Generation,
	    .OutputExtent = m_frameGraphSettings.OutputExtent,
	    .FinalColorLdr = finalColor
	};
}
