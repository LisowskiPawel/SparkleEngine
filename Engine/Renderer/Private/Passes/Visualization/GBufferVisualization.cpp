#include "Passes/Visualization/GBufferVisualization.h"

#include "Frame/RenderFrame.h"
#include "Frame/Graph/RenderFrameGraphResources.h"
#include "FrameGraph/Builder/FrameGraphBuilder.h"
#include "Passes/Visualization/GBufferVisualizationShader.h"
#include "View/RenderView.h"

void AddGBufferVisualizationPass(FrameGraphBuilder& builder, const RenderFrame& frame, RenderViewportExtent sceneExtent, const RenderFrameGraphResources& resources)
{
	const GBufferRenderTargets& gbuffer = resources.Transient.GBuffer;

	auto& parameters = builder.AllocParameters<GBufferVisualizationCS>();
	parameters->SceneColor = resources.Transient.Scene.SceneColor;
	parameters->GBufferBaseColor = gbuffer.BaseColor;
	parameters->GBufferWorldNormal = gbuffer.WorldNormal;
	parameters->GBufferWorldTangent = gbuffer.WorldTangent;
	parameters->GBufferMaterial = gbuffer.Material;
	parameters->GBufferEmissive = gbuffer.Emissive;
	parameters->GBufferSubsurface = gbuffer.Subsurface;

	parameters->View = frame.View.uniform;

	builder.Dispatch<GBufferVisualizationCS>(parameters, ComputeDispatchDesc::Cover2D(sceneExtent, 8u, 8u));
}
