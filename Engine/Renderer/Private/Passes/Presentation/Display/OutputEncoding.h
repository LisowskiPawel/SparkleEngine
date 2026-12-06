#pragma once

#include "FrameGraph/FrameGraphTextureHandle.h"
#include "Renderer/Public/Viewport/ViewportContracts.h"

class FrameGraphBuilder;

FrameGraphTextureHandle AddOutputEncodingPass(FrameGraphBuilder& builder, RenderViewportExtent outputExtent, FrameGraphTextureHandle displayLinearColor);
