#include "../../../PCH.h"
#include "Passes/Presentation/Display/ToneMapping.h"

#include "Core/Public/Math/MathUtils.h"
#include "Frame/Graph/RenderFrameGraphFormats.h"
#include "FrameGraph/Builder/FrameGraphBuilder.h"
#include "FrameGraph/FrameGraphTextureDesc.h"
#include "Passes/Presentation/Display/ToneMappingShader.h"

FrameGraphTextureHandle AddToneMappingPass(
    FrameGraphBuilder& builder,
    RenderViewportExtent outputExtent,
    EngineToneMapper toneMapper,
    FrameGraphTextureHandle sceneColor,
    FrameGraphTextureHandle exposure)
{
	const FrameGraphTextureDesc toneMappedColorDesc = FrameGraphTextureDesc::CreateColor("ToneMappedSceneColor", outputExtent.Width, outputExtent.Height, RenderFrameGraphFormats::SceneColor);
	const FrameGraphTextureHandle toneMappedColor = builder.CreateTexture(toneMappedColorDesc);

	auto& parameters = builder.AllocParameters<ToneMappingCS>();
	parameters->SceneColor = builder.CreateSRV(sceneColor);
	parameters->ExposureTexture = builder.CreateSRV(exposure);
	parameters->ToneMappedColor = builder.CreateUAV(toneMappedColor);

	parameters->ToneMapper = static_cast<std::uint32_t>(toneMapper);

	const std::uint32_t groupCountX = MathUtils::DivideRoundUp(outputExtent.Width, 8u);
	const std::uint32_t groupCountY = MathUtils::DivideRoundUp(outputExtent.Height, 8u);

	builder.Dispatch<ToneMappingCS>(parameters, ComputeDispatchDesc{groupCountX, groupCountY, 1u});

	return toneMappedColor;
}
