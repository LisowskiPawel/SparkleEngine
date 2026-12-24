#include "Passes/Presentation/PresentationPasses.h"

#include "Frame/RenderFrame.h"
#include "Frame/Graph/RenderFrameGraphResources.h"
#include "Frame/Graph/RenderFrameGraphSettings.h"
#include "FrameGraph/FrameGraph.h"
#include "Passes/Presentation/PresentationPolicy.h"
#include "Passes/Presentation/Display/ToneMapping.h"
#include "Passes/Presentation/Display/OutputEncoding.h"

static void CopyEncodedColorToBackBuffer(FrameGraph& graph, FrameGraphTextureHandle backBuffer, FrameGraphTextureHandle encodedColor)
{
	graph.AddPass(
		"CopyEncodedColorToBackBuffer",
		EFrameGraphPassKind::Transfer,
		[backBuffer, encodedColor](PassResourceBuilder& resources)
		{
			resources.DeclareUsage(encodedColor, ResourceUsage::CopySource, "Source");
			resources.DeclareUsage(backBuffer, ResourceUsage::CopyDest, "Destination");
		},
		[backBuffer, encodedColor](PassCommandContext& context) { context.Resources.CopyTexture(context.Commands.GetRenderCommandList(), backBuffer, encodedColor); },
		ERhiQueueType::Copy);
}

FrameGraphTextureHandle AddPresentationPasses(
	FrameGraph& graph,
	const RenderFrame& frame,
	const RenderFrameGraphSettings& settings,
	FrameGraphTextureHandle resolvedSceneColor,
	const RenderFrameGraphResources& resources)
{
	FrameGraphTextureHandle displayLinearColor = resolvedSceneColor;
	if (IsSceneColorHdr(frame.View.viewMode))
	{
		displayLinearColor = AddToneMappingPass(graph, settings.OutputExtent, frame.View.displaySettings.ToneMapper, resolvedSceneColor, resources.Transient.Exposure);
	}

	const FrameGraphTextureHandle encodedColor = AddOutputEncodingPass(graph, settings.OutputExtent, displayLinearColor);
	if (settings.PresentationTarget == FramePresentationTarget::BackBuffer)
	{
		CopyEncodedColorToBackBuffer(graph, resources.BackBuffer, encodedColor);
	}
	return encodedColor;
}
