// Encodes display-referred color into the signal the presentation surface stores.

#pragma once

#include "FrameGraph/FrameGraphResourceHandle.h"
#include "Renderer/Public/Viewport/ViewportContracts.h"

class FrameGraph;

FrameGraphTextureHandle AddOutputEncodingPass(FrameGraph& graph, RenderViewportExtent outputExtent, FrameGraphTextureHandle displayLinearColor);
