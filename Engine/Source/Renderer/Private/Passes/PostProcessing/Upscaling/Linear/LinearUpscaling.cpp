// Resizes one frame to the output resolution with bilinear filtering.

#include "Passes/PostProcessing/Upscaling/Linear/LinearUpscaling.h"

#include "Core/Public/Diagnostics/Error.h"
#include "FrameGraph/FrameGraph.h"
#include "FrameGraph/ShaderParameters/ShaderParameterMacros.h"
#include "Passes/PostProcessing/Upscaling/UpscalingSettings.h"
#include "RHI/Public/Resources/RhiSamplerDesc.h"
#include "RHI/Public/Shaders/GlobalShader.h"

#include <algorithm>
#include <cstdint>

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

// FidelityFX FSR 2, ffxFsr2GetUpscaleRatioFromQualityMode and ffxFsr2GetRenderResolutionFromQualityMode.
// Use the spatial scale of each preset without running a temporal resolve.
static float GetLinearUpscaleRatio()
{
	switch (GetUpscalerQualityMode())
	{
		case UpscalerQualityMode::Native:
			return 1.0f;
		case UpscalerQualityMode::Quality:
			return 1.5f;
		case UpscalerQualityMode::Balanced:
			return 1.7f;
		case UpscalerQualityMode::Performance:
			return 2.0f;
		case UpscalerQualityMode::UltraPerformance:
			return 3.0f;
	}

	throw Diagnostics::Error("Unknown linear upscaling quality mode.");
}

RenderViewportExtent ResolveLinearRenderExtent(RenderViewportExtent outputExtent)
{
	const float ratio = GetLinearUpscaleRatio();
	const auto width = static_cast<std::uint32_t>(static_cast<float>(outputExtent.Width) / ratio);
	const auto height = static_cast<std::uint32_t>(static_cast<float>(outputExtent.Height) / ratio);

	// A texture needs at least one texel on each axis, even for a one-pixel viewport.
	return {(std::max) (1u, width), (std::max) (1u, height)};
}

FrameGraphTextureHandle AddLinearUpscalingPass(FrameGraph& graph, FrameGraphTextureHandle source, RenderViewportExtent outputExtent)
{
	const FrameGraphTextureHandle output = graph.CreateTexture({.Name = "UpscaledSceneColor", .Extent = outputExtent, .Format = PixelFormat::R16G16B16A16_Float});
	auto* parameters = graph.AllocParameters<FilteredCopyCS>();
	parameters->SourceTexture = source;
	parameters->DestinationTexture = output;

	const ComputeDispatchDesc groupCount = ComputeDispatchDesc::Cover2D(outputExtent, 8u, 8u);
	graph.Dispatch<FilteredCopyCS>(parameters, groupCount);
	return output;
}
