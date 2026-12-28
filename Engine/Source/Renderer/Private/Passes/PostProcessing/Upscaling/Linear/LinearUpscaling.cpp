// Resizes the lit scene to the output resolution with bilinear filtering, which every device can do.

#include "Passes/PostProcessing/Upscaling/Linear/LinearUpscaling.h"

#include "FrameGraph/FrameGraph.h"
#include "FrameGraph/ShaderParameters/ShaderParameterMacros.h"
#include "Passes/Lighting/LitSceneColor.h"
#include "RHI/Public/Resources/RhiSamplerDesc.h"
#include "RHI/Public/Shaders/GlobalShader.h"

class LinearUpscalingCS final : public GlobalShader<LinearUpscalingCS>
{
public:
	BEGIN_SHADER_PARAMETER_STRUCT(Parameters, )
		SHADER_PARAMETER_TEXTURE_UAV(RWTexture2D, UpscaledSceneColor)
		SHADER_PARAMETER_TEXTURE_SRV(Texture2D, SceneColor)
		SHADER_PARAMETER_STATIC_SAMPLER(SamplerLinearClamp, RhiSamplerDesc{.Address = MakeRhiSamplerAddressModes(RhiSamplerAddressMode::Clamp)})
	END_SHADER_PARAMETER_STRUCT()
};

IMPLEMENT_GLOBAL_SHADER(LinearUpscalingCS, "/Engine/Passes/PostProcessing/Upscaling/Linear/LinearUpscaling.hlsl", "main", Compute);

FrameGraphTextureHandle AddLinearUpscalingPass(FrameGraph& graph, const LitSceneColor& sceneColor, RenderViewportExtent outputExtent)
{
	if (sceneColor.Extent == outputExtent)
	{
		return sceneColor.Texture;
	}

	const FrameGraphTextureHandle upscaledColor = graph.CreateTexture({.name = "LinearUpscaledSceneColor", .extent = outputExtent, .format = PixelFormat::R16G16B16A16_Float});

	auto* parameters = graph.AllocParameters<LinearUpscalingCS>();
	parameters->SceneColor = sceneColor.Texture;
	parameters->UpscaledSceneColor = upscaledColor;

	const auto groupCount = ComputeDispatchDesc::Cover2D(outputExtent, 8u, 8u);
	graph.Dispatch<LinearUpscalingCS>(parameters, groupCount);
	return upscaledColor;
}
