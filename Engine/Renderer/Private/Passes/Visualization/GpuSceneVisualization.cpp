#include "Passes/Visualization/GpuSceneVisualization.h"

#include "Frame/Graph/RenderFrameGraphResources.h"
#include "FrameGraph/Builder/FrameGraphBuilder.h"
#include "Passes/Visualization/GpuSceneVisualizationShader.h"

void AddGpuSceneVisualizationPass(FrameGraphBuilder& builder, RenderViewportExtent sceneExtent, const RenderFrameGraphResources& resources)
{
	auto& parameters = builder.AllocParameters<GpuSceneVisualizationCS>();
	parameters->SceneColor = resources.Transient.Scene.SceneColor;
	parameters->GBufferInstanceIdentity = resources.Transient.GBuffer.InstanceIdentity;

	builder.Dispatch<GpuSceneVisualizationCS>(parameters, ComputeDispatchDesc::Cover2D(sceneExtent, 8u, 8u));
}
