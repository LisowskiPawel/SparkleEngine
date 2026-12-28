// The visibility signal that carries direct-light shadows from the trace to the lighting.

#pragma once

#include "FrameGraph/FrameGraphResourceHandle.h"
#include "Renderer/Public/Viewport/ViewportContracts.h"

class FrameGraph;

FrameGraphTextureHandle CreateDirectShadowSignal(FrameGraph& graph, RenderViewportExtent sceneExtent);
