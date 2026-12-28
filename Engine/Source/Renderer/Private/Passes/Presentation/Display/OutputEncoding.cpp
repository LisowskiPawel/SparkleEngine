// Encodes display-referred color into the signal the presentation surface stores.

#include "Passes/Presentation/Display/OutputEncoding.h"

#include "FrameGraph/FrameGraph.h"
#include "FrameGraph/ShaderParameters/ShaderParameterMacros.h"
#include "RHI/Public/Presentation/RhiPresentationService.h"
#include "RHI/Public/Shaders/GlobalShader.h"

class OutputEncodingCS final : public GlobalShader<OutputEncodingCS>
{
public:
	BEGIN_SHADER_PARAMETER_STRUCT(Parameters, OutputEncodingCS)
		SHADER_PARAMETER_TEXTURE_UAV(RWTexture2D, EncodedColor)
		SHADER_PARAMETER_TEXTURE_SRV(Texture2D, DisplayLinearColor)
	END_SHADER_PARAMETER_STRUCT()
};

IMPLEMENT_GLOBAL_SHADER(OutputEncodingCS, "/Engine/Passes/Presentation/Display/OutputEncoding.hlsl", "main", Compute);

FrameGraphTextureHandle AddOutputEncodingPass(FrameGraph& graph, RenderViewportExtent outputExtent, FrameGraphTextureHandle displayLinearColor)
{
	const FrameGraphTextureHandle encodedColor = graph.CreateTexture({.name = "EncodedSceneColor", .extent = outputExtent, .format = kRhiSdrColorFormat});

	auto* parameters = graph.AllocParameters<OutputEncodingCS>();
	parameters->DisplayLinearColor = displayLinearColor;
	parameters->EncodedColor = encodedColor;

	const auto groupCount = ComputeDispatchDesc::Cover2D(outputExtent, 8u, 8u);
	graph.Dispatch<OutputEncodingCS>(parameters, groupCount);

	return encodedColor;
}
