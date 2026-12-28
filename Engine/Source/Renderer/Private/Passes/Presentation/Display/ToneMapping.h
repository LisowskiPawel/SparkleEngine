// Turns exposed HDR scene color into display-referred color.

#pragma once

#include "FrameGraph/FrameGraphResourceHandle.h"
#include "Renderer/Public/Viewport/ViewportContracts.h"

class FrameGraph;

FrameGraphTextureHandle AddToneMappingPass(FrameGraph& graph, RenderViewportExtent outputExtent, FrameGraphTextureHandle sceneColor, FrameGraphTextureHandle exposure);
