#include "Passes/Visualization/LightingVisualization.h"

#include "Passes/RenderFrameGraphResources.h"
#include "FrameGraph/FrameGraph.h"
#include "Passes/SceneShaderParameters.h"
#include "Passes/Visualization/LightingVisualizationShader.h"

void AddLightingVisualizationPass(FrameGraph& graph, const RenderFrame& frame, RenderViewportExtent sceneExtent, const RenderFrameGraphResources& resources)
{
	const auto& lighting = resources.Transient.Lighting;
	auto& parameters = graph.AllocParameters<LightingVisualizationCS>();
	parameters->SceneColor = resources.Transient.Scene.SceneColor;
	parameters->GBufferBaseColor = resources.Transient.GBuffer.BaseColor;
	parameters->DirectDiffuse = lighting.DirectDiffuse;
	parameters->DirectSpecular = lighting.DirectSpecular;
	parameters->DirectSubsurface = lighting.DirectSubsurface;
	parameters->IndirectDiffuse = lighting.IndirectDiffuse;
	parameters->IndirectSpecular = lighting.IndirectSpecular;
	BindSceneShaderParameters(frame, parameters, resources);

	const auto groupCount = ComputeDispatchDesc::Cover2D(sceneExtent, 8u, 8u);
	graph.Dispatch<LightingVisualizationCS>(parameters, groupCount);
}
