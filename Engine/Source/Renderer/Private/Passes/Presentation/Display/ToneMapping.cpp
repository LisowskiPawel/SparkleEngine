#include "Passes/Presentation/Display/ToneMapping.h"

#include "Passes/RenderFrameGraphFormats.h"
#include "FrameGraph/FrameGraph.h"
#include "FrameGraph/FrameGraphTextureDesc.h"
#include "Passes/Presentation/Display/ToneMappingShader.h"

FrameGraphTextureHandle AddToneMappingPass(FrameGraph& graph, RenderViewportExtent outputExtent, EngineToneMapper toneMapper, FrameGraphTextureHandle sceneColor, FrameGraphTextureHandle exposure)
{
	const FrameGraphTextureDesc toneMappedColorDesc = FrameGraphTextureDesc::CreateColor("ToneMappedSceneColor", outputExtent.Width, outputExtent.Height, RenderFrameGraphFormats::SceneColor);
	const FrameGraphTextureHandle toneMappedColor = graph.CreateTexture(toneMappedColorDesc);

	auto& parameters = graph.AllocParameters<ToneMappingCS>();
	parameters->SceneColor = sceneColor;
	parameters->ExposureTexture = exposure;
	parameters->ToneMappedColor = toneMappedColor;

	parameters->ToneMapper = static_cast<std::uint32_t>(toneMapper);

	const auto groupCount = ComputeDispatchDesc::Cover2D(outputExtent, 8u, 8u);
	graph.Dispatch<ToneMappingCS>(parameters, groupCount);

	return toneMappedColor;
}
