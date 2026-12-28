// Moves the exposure toward what the metered luminance asks for, at the speed the eye would adapt.

#pragma once

#include "FrameGraph/FrameGraphResourceHandle.h"
#include "Renderer/Public/Settings/EngineRenderingDisplayTypes.h"

class FrameGraph;
struct RenderFrame;

// Returns the exposure this frame is displayed with.
FrameGraphTextureHandle AddExposureAdaptationPass(FrameGraph& graph, const RenderFrame& frame, const EngineExposureSettings& settings, FrameGraphTextureHandle averageLuminance);
