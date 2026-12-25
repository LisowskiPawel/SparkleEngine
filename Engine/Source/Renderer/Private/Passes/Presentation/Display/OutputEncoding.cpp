#include "Passes/Presentation/Display/OutputEncoding.h"

#include "FrameGraph/FrameGraph.h"
#include "FrameGraph/FrameGraphTextureDesc.h"
#include "Passes/Presentation/Display/OutputEncodingShader.h"
#include "RHI/Public/Presentation/RhiPresentationDefaults.h"

FrameGraphTextureHandle AddOutputEncodingPass(FrameGraph& graph, RenderViewportExtent outputExtent, FrameGraphTextureHandle displayLinearColor)
{
	const FrameGraphTextureDesc encodedColorDesc = FrameGraphTextureDesc::CreateColor("EncodedSceneColor", outputExtent.Width, outputExtent.Height, RhiPresentationDefaults::SdrColorFormat);
	const FrameGraphTextureHandle encodedColor = graph.CreateTexture(encodedColorDesc);

	auto& parameters = graph.AllocParameters<OutputEncodingCS>();
	parameters->DisplayLinearColor = displayLinearColor;
	parameters->EncodedColor = encodedColor;

	const auto groupCount = ComputeDispatchDesc::Cover2D(outputExtent, 8u, 8u);
	graph.Dispatch<OutputEncodingCS>(parameters, groupCount);

	return encodedColor;
}
