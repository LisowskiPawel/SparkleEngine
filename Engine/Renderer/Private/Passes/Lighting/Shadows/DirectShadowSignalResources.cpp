#include "Passes/Lighting/Shadows/DirectShadowSignalResources.h"

#include "Frame/Graph/RenderFrameGraphResources.h"
#include "FrameGraph/FrameGraph.h"
#include "FrameGraph/FrameGraphTextureDesc.h"
#include "RHI/Public/Formats/PixelFormat.h"

void CreateDirectShadowSignalResources(FrameGraph& graph, RenderViewportExtent sceneExtent, RenderFrameGraphResources& resources)
{
	const FrameGraphTextureDesc visibilityDesc = FrameGraphTextureDesc::CreateColor("ShadowVisibilitySignalRaw", sceneExtent.Width, sceneExtent.Height, PixelFormat::R32_Float);
	resources.Transient.ShadowVisibilitySignal = graph.CreateTexture(visibilityDesc);
}
