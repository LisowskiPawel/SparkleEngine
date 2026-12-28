// Puts the encoded frame into the swap chain's back buffer.

#include "Passes/Presentation/Display/BackBufferCopy.h"

#include "FrameGraph/Execution/FrameGraphPassResources.h"
#include "FrameGraph/Execution/PassCommandContext.h"
#include "FrameGraph/FrameGraph.h"
#include "RHI/Public/Presentation/RhiPresentationService.h"

void AddBackBufferCopyPass(FrameGraph& graph, FrameGraphTextureHandle encodedColor, RenderViewportExtent outputExtent)
{
	const FrameGraphTextureHandle backBuffer = graph.RegisterBackBuffer({.Name = "BackBuffer", .Extent = outputExtent, .Format = kRhiSdrColorFormat});

	graph.AddPass(
		"CopyEncodedColorToBackBuffer",
		FrameGraphPassKind::Transfer,
		{{encodedColor, ResourceUsage::CopySource}, {backBuffer, ResourceUsage::CopyDest}},
		[backBuffer, encodedColor](PassCommandContext& context) { context.Resources.CopyTexture(context.CommandList, backBuffer, encodedColor); });
}
