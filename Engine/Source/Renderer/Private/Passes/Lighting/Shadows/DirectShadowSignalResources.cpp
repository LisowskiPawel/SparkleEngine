// The visibility signal that carries direct-light shadows from the trace to the lighting.

#include "Passes/Lighting/Shadows/DirectShadowSignalResources.h"

#include "FrameGraph/FrameGraph.h"
#include "Passes/Lighting/Shadows/ShadowSettings.h"

#include <array>

FrameGraphTextureHandle CreateDirectShadowSignal(FrameGraph& graph, RenderViewportExtent sceneExtent)
{
	const FrameGraphTextureHandle signal = graph.CreateTexture({.Name = "ShadowVisibilitySignalRaw", .Extent = sceneExtent, .Format = PixelFormat::R16G16B16A16_Float});

	// The trace writes every pixel, so only a signal no trace will fill needs defined contents.
	const bool bIsDirectShadowsActive = IsDirectShadowsActive();
	if (!bIsDirectShadowsActive)
	{
		graph.ClearColorAttachments("DirectShadowSignalClear", std::array{signal});
	}

	return signal;
}
