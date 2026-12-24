#pragma once

struct RenderFrame;

#include "FrameGraph/FrameGraphResourceHandle.h"

class FrameGraph;
struct RenderFrameGraphResources;

void AddExposureAdaptationPass(FrameGraph& graph, const RenderFrame& frame, FrameGraphTextureHandle luminanceMoments, const RenderFrameGraphResources& resources);
