#pragma once

struct RenderFrame;

#include "Frame/RenderFrameGraphResources.h"

class FrameGraph;

void AddRestirIndirectResolvePass(FrameGraph& graph, const RenderFrame& frame, RenderViewportExtent sceneExtent, const RenderFrameGraphResources& resources);
