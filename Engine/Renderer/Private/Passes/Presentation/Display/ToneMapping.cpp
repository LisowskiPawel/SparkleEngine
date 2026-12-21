#include "Passes/Presentation/Display/ToneMapping.h"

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
	parameters->SceneColor = sceneColor;
	parameters->ExposureTexture = exposure;
	parameters->ToneMappedColor = toneMappedColor;

	parameters->ToneMapper = static_cast<std::uint32_t>(toneMapper);

	builder.Dispatch<ToneMappingCS>(parameters, ComputeDispatchDesc::Cover2D(outputExtent, 8u, 8u));

	return toneMappedColor;
}
