#include "Passes/Presentation/Display/OutputEncoding.h"

#include "FrameGraph/Builder/FrameGraphBuilder.h"
#include "FrameGraph/FrameGraphTextureDesc.h"
#include "Passes/Presentation/Display/OutputEncodingShader.h"
#include "RHI/Public/Presentation/RhiPresentationDefaults.h"

FrameGraphTextureHandle AddOutputEncodingPass(FrameGraphBuilder& builder, RenderViewportExtent outputExtent, FrameGraphTextureHandle displayLinearColor)
{
	const FrameGraphTextureDesc encodedColorDesc = FrameGraphTextureDesc::CreateColor("EncodedSceneColor", outputExtent.Width, outputExtent.Height, RhiPresentationDefaults::SdrColorFormat);
	const FrameGraphTextureHandle encodedColor = builder.CreateTexture(encodedColorDesc);

	auto& parameters = builder.AllocParameters<OutputEncodingCS>();
	parameters->DisplayLinearColor = displayLinearColor;
	parameters->EncodedColor = encodedColor;

	builder.Dispatch<OutputEncodingCS>(parameters, ComputeDispatchDesc::Cover2D(outputExtent, 8u, 8u));

	return encodedColor;
}
