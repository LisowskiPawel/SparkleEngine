#include "Passes/Presentation/Upscaling/LinearUpscale.h"

#include "FrameGraph/Builder/FrameGraphBuilder.h"
#include "Passes/Presentation/Upscaling/LinearUpscaleShader.h"
#include "RHI/Public/Samplers/RhiSamplerDesc.h"

void AddLinearUpscalePass(FrameGraphBuilder& builder, FrameGraphTextureHandle inputColor, FrameGraphTextureHandle outputColor, RenderViewportExtent outputExtent)
{
	auto& parameters = builder.AllocParameters<LinearUpscaleCS>();
	parameters->ScalingInputColor = inputColor;
	parameters->ScalingOutputColor = outputColor;

	parameters->SamplerLinearClamp = RhiSamplerDesc{
		.MinMagFilter = RhiSamplerMinMagFilter::Linear,
		.MipFilter = RhiSamplerMipFilter::Linear,
		.Address = MakeRhiSamplerAddressModes(RhiSamplerAddressMode::Clamp)
	};

	builder.Dispatch<LinearUpscaleCS>(parameters, ComputeDispatchDesc::Cover2D(outputExtent, 8u, 8u));
}
