// Meters scene luminance through a histogram, so small bright or dark areas do not dominate the exposure.

#pragma once

#include "FrameGraph/FrameGraphResourceHandle.h"
#include "Renderer/Public/Viewport/ViewportContracts.h"

class FrameGraph;

// Returns one pixel with the average luminance, zero where no pixel of the scene could be measured.
FrameGraphTextureHandle AddExposureHistogramPasses(FrameGraph& graph, FrameGraphTextureHandle sceneColor, RenderViewportExtent extent);
