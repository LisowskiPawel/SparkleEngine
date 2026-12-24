#include "Passes/Presentation/Upscaling/LinearUpscale.h"

#include "FrameGraph/FrameGraph.h"
#include "Passes/Presentation/Upscaling/LinearUpscaleShader.h"

void AddLinearUpscalePass(FrameGraph& graph, FrameGraphTextureHandle inputColor, FrameGraphTextureHandle outputColor, RenderViewportExtent outputExtent)
{
	auto& parameters = graph.AllocParameters<LinearUpscaleCS>();
	parameters->ScalingInputColor = inputColor;
	parameters->ScalingOutputColor = outputColor;

	graph.Dispatch<LinearUpscaleCS>(parameters, ComputeDispatchDesc::Cover2D(outputExtent, 8u, 8u));
}
