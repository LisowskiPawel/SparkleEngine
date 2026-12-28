// Meters scene luminance through a histogram, so small bright or dark areas do not dominate the exposure.

#pragma once

#include "FrameGraph/FrameGraphResourceHandle.h"

class FrameGraph;
struct LitSceneColor;

// Returns one pixel with the average luminance, zero where no pixel of the scene could be measured.
FrameGraphTextureHandle AddExposureHistogramPasses(FrameGraph& graph, const LitSceneColor& sceneColor);
