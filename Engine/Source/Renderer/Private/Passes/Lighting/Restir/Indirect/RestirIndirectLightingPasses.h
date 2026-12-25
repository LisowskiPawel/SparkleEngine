#pragma once

struct RenderFrame;

#include "Passes/RenderFrameGraphResources.h"
#include "Renderer/Public/Viewport/ViewportContracts.h"

class FrameGraph;

void AddRestirIndirectLightingPasses(FrameGraph& graph, const RenderFrame& frame, RenderViewportExtent sceneExtent, RenderFrameGraphResources& resources);
