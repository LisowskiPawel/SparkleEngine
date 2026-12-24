#include "Passes/GBuffer/SkyMotionVector.h"

#include "Frame/RenderFrame.h"
#include "Frame/Graph/RenderFrameGraphResources.h"
#include "FrameGraph/FrameGraph.h"
#include "Passes/GBuffer/SkyMotionVectorShader.h"
#include "Passes/Lighting/Sky/Sky.h"
#include "View/RenderView.h"

void AddSkyMotionVectorPass(FrameGraph& graph, const RenderFrame& frame, RenderViewportExtent sceneExtent, const RenderFrameGraphResources& resources)
{
	if (!CVarSkyEnabled.Get())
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

	graph.Dispatch<SkyMotionVectorCS>(parameters, ComputeDispatchDesc::Cover2D(sceneExtent, 8u, 8u), ERhiQueueType::Compute);
}
