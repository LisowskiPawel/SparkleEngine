#include "../../../PCH.h"
#include "Passes/Presentation/Display/OutputEncoding.h"

#include "Core/Public/Math/MathUtils.h"
#include "FrameGraph/Builder/FrameGraphBuilder.h"
#include "FrameGraph/FrameGraphTextureDesc.h"
#include "Passes/Presentation/Display/OutputEncodingShader.h"
#include "RHI/Public/Presentation/RhiPresentationDefaults.h"

FrameGraphTextureHandle AddOutputEncodingPass(FrameGraphBuilder& builder, RenderViewportExtent outputExtent, FrameGraphTextureHandle displayLinearColor)
{
	const FrameGraphTextureDesc encodedColorDesc = FrameGraphTextureDesc::CreateColor("EncodedSceneColor", outputExtent.Width, outputExtent.Height, RhiPresentationDefaults::SdrColorFormat);
	const FrameGraphTextureHandle encodedColor = builder.CreateTexture(encodedColorDesc);

	auto& parameters = builder.AllocParameters<OutputEncodingCS>();
	parameters->DisplayLinearColor = builder.CreateSRV(displayLinearColor);
	parameters->EncodedColor = builder.CreateUAV(encodedColor);

	const std::uint32_t groupCountX = MathUtils::DivideRoundUp(outputExtent.Width, 8u);
	const std::uint32_t groupCountY = MathUtils::DivideRoundUp(outputExtent.Height, 8u);

	builder.Dispatch<OutputEncodingCS>(parameters, ComputeDispatchDesc{groupCountX, groupCountY, 1u});

	return encodedColor;
}
