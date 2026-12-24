#pragma once

#include "FrameGraph/FrameGraphResourceHandle.h"
#include "Renderer/Public/Viewport/ViewportContracts.h"

class FrameGraph;

FrameGraphTextureHandle AddExposureHistogramPasses(FrameGraph& graph, FrameGraphTextureHandle sceneColor, RenderViewportExtent extent);
FrameGraphTextureHandle AddExposureDownsamplePasses(FrameGraph& graph, FrameGraphTextureHandle sceneColor, RenderViewportExtent extent);
