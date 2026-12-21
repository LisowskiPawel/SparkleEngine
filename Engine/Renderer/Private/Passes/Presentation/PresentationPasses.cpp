#include "Passes/Presentation/PresentationPasses.h"

#include "Frame/RenderFrame.h"
#include "Frame/Graph/RenderFrameGraphResources.h"
#include "Frame/Graph/RenderFrameGraphSettings.h"
#include "FrameGraph/Builder/FrameGraphBuilder.h"
#include "Passes/Presentation/PresentationPolicy.h"
#include "Passes/Presentation/Display/ToneMapping.h"
#include "Passes/Presentation/Display/OutputEncoding.h"

static void CopyEncodedColorToBackBuffer(FrameGraphBuilder& builder, FrameGraphTextureHandle backBuffer, FrameGraphTextureHandle encodedColor)
{
	builder.AddPass(
		"CopyEncodedColorToBackBuffer",
		EFrameGraphPassKind::Transfer,
		[backBuffer, encodedColor](PassResourceBuilder& resources)
		{
			resources.DeclareUsage(encodedColor.GetResourceHandle(), ResourceUsage::CopySource, "Source");
			resources.DeclareUsage(backBuffer.GetResourceHandle(), ResourceUsage::CopyDest, "Destination");
		},
		[backBuffer, encodedColor](PassCommandContext& context) { context.Resources.CopyTexture(context.Commands.GetRenderCommandList(), backBuffer, encodedColor); },
		EFrameGraphQueuePreference::Copy);
}

void AddPresentationPasses(
	FrameGraphBuilder& builder,
	const RenderFrame& frame,
	const RenderFrameGraphSettings& settings,
	FrameGraphTextureHandle resolvedSceneColor,
	RenderFrameGraphResources& resources)
{
	FrameGraphTextureHandle displayLinearColor = resolvedSceneColor;
	if (IsSceneColorHdr(frame.View.viewMode))
	{
		displayLinearColor = AddToneMappingPass(builder, settings.OutputExtent, frame.View.displaySettings.ToneMapper, resolvedSceneColor, resources.Transient.Exposure);
	}

	const FrameGraphTextureHandle encodedColor = AddOutputEncodingPass(builder, settings.OutputExtent, displayLinearColor);
	if (settings.PresentationTarget == FramePresentationTarget::BackBuffer)
	{
		CopyEncodedColorToBackBuffer(builder, resources.BackBuffer, encodedColor);
	}
	resources.ViewportProducts.FinalColorLdr = encodedColor;
}
