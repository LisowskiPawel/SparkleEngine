#include "Passes/GBuffer/SkyMotionVector.h"

#include "Passes/RenderFrame.h"
#include "Passes/RenderFrameGraphResources.h"
#include "FrameGraph/FrameGraph.h"
#include "Passes/GBuffer/SkyMotionVectorShader.h"
#include "Scene/LightRenderingControls.h"
#include "View/RenderView.h"

void AddSkyMotionVectorPass(FrameGraph& graph, const RenderFrame& frame, RenderViewportExtent sceneExtent, const RenderFrameGraphResources& resources)
{
	if (!IsSkyRenderingEnabled())
	{
		return;
	}
	const GBufferRenderTargets& targets = resources.Transient.GBuffer;

	auto& parameters = graph.AllocParameters<SkyMotionVectorCS>();
	parameters->GBufferDeviceZ = targets.DeviceZ;
	parameters->GBufferMotionVector = targets.MotionVector;

	parameters->View = frame.View.uniform;
	parameters->ViewCamera = frame.View.cameraUniform;
	parameters->ViewTemporal = frame.View.temporalUniform;

	const auto groupCount = ComputeDispatchDesc::Cover2D(sceneExtent, 8u, 8u);
	graph.Dispatch<SkyMotionVectorCS>(parameters, groupCount, ERhiQueueType::Compute);
}
