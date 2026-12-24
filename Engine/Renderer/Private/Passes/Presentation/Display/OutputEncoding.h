#pragma once

#include "FrameGraph/FrameGraphResourceHandle.h"
#include "Renderer/Public/Viewport/ViewportContracts.h"

class FrameGraph;

FrameGraphTextureHandle AddOutputEncodingPass(FrameGraph& graph, RenderViewportExtent outputExtent, FrameGraphTextureHandle displayLinearColor);
