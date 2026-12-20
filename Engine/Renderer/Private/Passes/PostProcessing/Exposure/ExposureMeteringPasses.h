#pragma once

#include "FrameGraph/FrameGraphTextureHandle.h"
#include "Renderer/Public/Viewport/ViewportContracts.h"

class FrameGraphBuilder;

FrameGraphTextureHandle AddExposureHistogramPasses(FrameGraphBuilder& builder, FrameGraphTextureHandle sceneColor, RenderViewportExtent extent);
FrameGraphTextureHandle AddExposureDownsamplePasses(FrameGraphBuilder& builder, FrameGraphTextureHandle sceneColor, RenderViewportExtent extent);
