#pragma once

#include "FrameGraph/FrameGraphResourceHandle.h"
#include "Renderer/Public/Viewport/ViewportContracts.h"

class FrameGraph;

void AddLinearUpscalePass(FrameGraph& graph, FrameGraphTextureHandle inputColor, FrameGraphTextureHandle outputColor, RenderViewportExtent outputExtent);
