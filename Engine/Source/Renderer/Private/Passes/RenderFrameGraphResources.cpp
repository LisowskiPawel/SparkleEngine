#include "Passes/RenderFrameGraphResources.h"

#include "Passes/RenderFrameGraphFormats.h"
#include "Passes/RenderFrameGraphSettings.h"
#include "FrameGraph/FrameGraph.h"
#include "FrameGraph/FrameGraphTextureDesc.h"
#include "RHI/Public/Resources/RhiResourceState.h"
#include "RHI/Public/Presentation/RhiPresentationDefaults.h"

RenderFrameGraphResources CreateRenderFrameGraphResources(FrameGraph& graph, const RenderFrameGraphSettings& settings)
{
	RenderFrameGraphResources resources;

	const FrameGraphTextureDesc sceneColorDesc = FrameGraphTextureDesc::CreateColor("SceneColor", settings.RenderExtent.Width, settings.RenderExtent.Height, RenderFrameGraphFormats::SceneColor);
	resources.Transient.Scene.SceneColor = graph.CreateTexture(sceneColorDesc);

	const FrameGraphTextureDesc sceneDepthDesc = FrameGraphTextureDesc::CreateColor("SceneDepth", settings.RenderExtent.Width, settings.RenderExtent.Height, RenderFrameGraphFormats::SceneDepth);
	resources.Transient.Scene.SceneDepth = graph.CreateTexture(sceneDepthDesc);

	const FrameGraphTextureDesc exposureDesc = FrameGraphTextureDesc::CreateColor("Exposure", 1, 1, PixelFormat::R32G32B32A32_Float);
	resources.Transient.Exposure = graph.CreateTexture(exposureDesc);

	resources.History = DeclareFrameHistoryResources(graph);

	if (settings.PresentationTarget == FramePresentationTarget::BackBuffer)
	{
		const FrameGraphTextureDesc backBufferDesc = FrameGraphTextureDesc::CreateColor(
			"BackBuffer",
			settings.OutputExtent.Width,
			settings.OutputExtent.Height,
			RhiPresentationDefaults::SdrColorFormat);
		resources.BackBuffer = graph.ImportBackBuffer(backBufferDesc, RhiResourceState::Present);
	}

	return resources;
}
