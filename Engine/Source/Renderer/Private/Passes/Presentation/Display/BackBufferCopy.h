// Puts the encoded frame into the swap chain's back buffer.

#pragma once

#include "FrameGraph/FrameGraphResourceHandle.h"
#include "Renderer/Public/Viewport/ViewportContracts.h"

class FrameGraph;

void AddBackBufferCopyPass(FrameGraph& graph, FrameGraphTextureHandle encodedColor, RenderViewportExtent outputExtent);
