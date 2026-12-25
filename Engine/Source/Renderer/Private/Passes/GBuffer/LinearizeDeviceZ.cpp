#include "Passes/GBuffer/LinearizeDeviceZ.h"

#include "Passes/RenderFrame.h"
#include "Passes/RenderFrameGraphResources.h"
#include "FrameGraph/FrameGraph.h"
#include "Passes/GBuffer/SceneDepthShader.h"
#include "View/RenderView.h"

void AddLinearizeDeviceZPass(FrameGraph& graph, const RenderFrame& frame, RenderViewportExtent sceneExtent, const RenderFrameGraphResources& resources)
{
	auto& parameters = graph.AllocParameters<SceneDepthCS>();
	parameters->GBufferDeviceZ = resources.Transient.GBuffer.DeviceZ;
	parameters->SceneDepth = resources.Transient.Scene.SceneDepth;
	parameters->ViewCamera = frame.View.cameraUniform;

	const auto groupCount = ComputeDispatchDesc::Cover2D(sceneExtent, 8u, 8u);
	graph.Dispatch<SceneDepthCS>(parameters, groupCount, ERhiQueueType::Compute);
}
