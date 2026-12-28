// Turns exposed HDR scene color into display-referred color.

#include "Passes/Presentation/Display/ToneMapping.h"

#include "FrameGraph/FrameGraph.h"
#include "FrameGraph/ShaderParameters/ShaderParameterMacros.h"
#include "Passes/Presentation/Display/ToneMappingSettings.h"
#include "RHI/Public/Shaders/GlobalShader.h"

class ToneMappingCS final : public GlobalShader<ToneMappingCS>
{
public:
	BEGIN_SHADER_PARAMETER_STRUCT(Parameters, ToneMappingCS)
		SHADER_PARAMETER_TEXTURE_UAV(RWTexture2D, ToneMappedColor)
		SHADER_PARAMETER_TEXTURE_SRV(Texture2D, SceneColor)
		SHADER_PARAMETER_TEXTURE_SRV(Texture2D, ExposureTexture)
		SHADER_PARAMETER(std::uint32_t, ToneMapper)
	END_SHADER_PARAMETER_STRUCT()
};

IMPLEMENT_GLOBAL_SHADER(ToneMappingCS, "/Engine/Passes/Presentation/Display/ToneMapping.hlsl", "main", Compute);

FrameGraphTextureHandle AddToneMappingPass(FrameGraph& graph, RenderViewportExtent outputExtent, FrameGraphTextureHandle sceneColor, FrameGraphTextureHandle exposure)
{
	const FrameGraphTextureHandle toneMappedColor = graph.CreateTexture({.Name = "ToneMappedSceneColor", .Extent = outputExtent, .Format = PixelFormat::R32G32B32A32_Float});

	auto* parameters = graph.AllocParameters<ToneMappingCS>();
	parameters->SceneColor = sceneColor;
	parameters->ExposureTexture = exposure;
	parameters->ToneMappedColor = toneMappedColor;

	const auto toneMapper = GetToneMapper();
	parameters->ToneMapper = static_cast<std::uint32_t>(toneMapper);

	const auto groupCount = ComputeDispatchDesc::Cover2D(outputExtent, 8u, 8u);
	graph.Dispatch<ToneMappingCS>(parameters, groupCount);

	return toneMappedColor;
}
