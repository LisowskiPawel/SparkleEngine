#include "Passes/Visualization/GpuSceneVisualization.h"

#include "Passes/RenderFrameGraphResources.h"
#include "FrameGraph/FrameGraph.h"
#include "Passes/Visualization/GpuSceneVisualizationShader.h"

void AddGpuSceneVisualizationPass(FrameGraph& graph, RenderViewportExtent sceneExtent, const RenderFrameGraphResources& resources)
{
	auto& parameters = graph.AllocParameters<GpuSceneVisualizationCS>();
	parameters->SceneColor = resources.Transient.Scene.SceneColor;
	parameters->GBufferInstanceIdentity = resources.Transient.GBuffer.InstanceIdentity;

	const auto groupCount = ComputeDispatchDesc::Cover2D(sceneExtent, 8u, 8u);
	graph.Dispatch<GpuSceneVisualizationCS>(parameters, groupCount);
}
