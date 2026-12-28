// Resizes one frame to the output resolution with bilinear filtering.

#pragma once

#include "FrameGraph/FrameGraphResourceHandle.h"
#include "Renderer/Public/Viewport/ViewportContracts.h"

class FrameGraph;

RenderViewportExtent ResolveLinearRenderExtent(RenderViewportExtent outputExtent);
FrameGraphTextureHandle AddLinearUpscalingPass(FrameGraph& graph, FrameGraphTextureHandle source, RenderViewportExtent outputExtent);
