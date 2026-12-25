#include "Passes/Visualization/GBufferVisualization.h"

#include "Passes/RenderFrame.h"
#include "Passes/RenderFrameGraphResources.h"
#include "FrameGraph/FrameGraph.h"
#include "Passes/Visualization/GBufferVisualizationShader.h"
#include "View/RenderView.h"

void AddGBufferVisualizationPass(FrameGraph& graph, const RenderFrame& frame, RenderViewportExtent sceneExtent, const RenderFrameGraphResources& resources)
{
	const GBufferRenderTargets& gbuffer = resources.Transient.GBuffer;

	auto& parameters = graph.AllocParameters<GBufferVisualizationCS>();
	parameters->SceneColor = resources.Transient.Scene.SceneColor;
	parameters->GBufferBaseColor = gbuffer.BaseColor;
	parameters->GBufferWorldNormal = gbuffer.WorldNormal;
	parameters->GBufferWorldTangent = gbuffer.WorldTangent;
	parameters->GBufferMaterial = gbuffer.Material;
	parameters->GBufferEmissive = gbuffer.Emissive;
	parameters->GBufferSubsurface = gbuffer.Subsurface;

	parameters->View = frame.View.uniform;

	const auto groupCount = ComputeDispatchDesc::Cover2D(sceneExtent, 8u, 8u);
	graph.Dispatch<GBufferVisualizationCS>(parameters, groupCount);
}
