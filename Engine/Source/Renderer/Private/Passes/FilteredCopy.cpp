// Copies a color texture to a new texture at the requested resolution with bilinear filtering.

#include "Passes/FilteredCopy.h"

#include "FrameGraph/FrameGraph.h"
#include "FrameGraph/ShaderParameters/ShaderParameterMacros.h"
#include "RHI/Public/Resources/RhiSamplerDesc.h"
#include "RHI/Public/Shaders/GlobalShader.h"

class FilteredCopyCS final : public GlobalShader<FilteredCopyCS>
{
public:
	BEGIN_SHADER_PARAMETER_STRUCT(Parameters, )
		SHADER_PARAMETER_TEXTURE_SRV(Texture2D, SourceTexture)
		SHADER_PARAMETER_STATIC_SAMPLER(SamplerLinearClamp, RhiSamplerDesc{.Address = MakeRhiSamplerAddressModes(RhiSamplerAddressMode::Clamp)})
		SHADER_PARAMETER_TEXTURE_UAV(RWTexture2D, DestinationTexture)
	END_SHADER_PARAMETER_STRUCT()
};

IMPLEMENT_GLOBAL_SHADER(FilteredCopyCS, "/Engine/Passes/FilteredCopy.hlsl", "main", Compute);

FrameGraphTextureHandle AddFilteredCopyPass(FrameGraph& graph, FrameGraphTextureHandle source, const FrameGraphTextureDesc& destination)
{
	const FrameGraphTextureHandle output = graph.CreateTexture(destination);
	auto* parameters = graph.AllocParameters<FilteredCopyCS>();
	parameters->SourceTexture = source;
	parameters->DestinationTexture = output;

	const ComputeDispatchDesc groupCount = ComputeDispatchDesc::Cover2D(destination.extent, 8u, 8u);
	graph.Dispatch<FilteredCopyCS>(parameters, groupCount);
	return output;
}
