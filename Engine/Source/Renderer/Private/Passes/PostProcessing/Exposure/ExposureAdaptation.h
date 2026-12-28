// Meters the lit scene and computes the exposure used for display and adaptation on the next frame.

#pragma once

#include "FrameGraph/FrameGraphResourceHandle.h"
#include "FrameGraph/Resources/PooledResource.h"

class FrameGraph;
struct LitSceneColor;
struct RenderFrame;

FrameGraphTextureHandle AddExposureAdaptationPass(FrameGraph& graph, const RenderFrame& frame, const LitSceneColor& sceneColor, PooledResourceRef& history);
