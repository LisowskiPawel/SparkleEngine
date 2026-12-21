#include "Passes/GBuffer/LinearizeDeviceZ.h"

#include "Frame/RenderFrame.h"
#include "Frame/Graph/RenderFrameGraphResources.h"
#include "FrameGraph/Builder/FrameGraphBuilder.h"
#include "Passes/GBuffer/SceneDepthShader.h"
#include "View/RenderView.h"

void AddLinearizeDeviceZPass(FrameGraphBuilder& builder, const RenderFrame& frame, RenderViewportExtent sceneExtent, const RenderFrameGraphResources& resources)
{
	auto& parameters = builder.AllocParameters<SceneDepthCS>();
	parameters->GBufferDeviceZ = resources.Transient.GBuffer.DeviceZ;
	parameters->SceneDepth = resources.Transient.Scene.SceneDepth;
	parameters->ViewCamera = frame.View.cameraUniform;

	builder.Dispatch<SceneDepthCS>(parameters, ComputeDispatchDesc::Cover2D(sceneExtent, 8u, 8u), EFrameGraphQueuePreference::AsyncCompute);
}
