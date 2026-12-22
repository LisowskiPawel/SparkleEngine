#include "Passes/Presentation/Upscaling/LinearUpscale.h"

#include "FrameGraph/Builder/FrameGraphBuilder.h"
#include "Passes/Presentation/Upscaling/LinearUpscaleShader.h"

void AddLinearUpscalePass(FrameGraphBuilder& builder, FrameGraphTextureHandle inputColor, FrameGraphTextureHandle outputColor, RenderViewportExtent outputExtent)
{
	auto& parameters = builder.AllocParameters<LinearUpscaleCS>();
	parameters->ScalingInputColor = inputColor;
	parameters->ScalingOutputColor = outputColor;

	builder.Dispatch<LinearUpscaleCS>(parameters, ComputeDispatchDesc::Cover2D(outputExtent, 8u, 8u));
}
