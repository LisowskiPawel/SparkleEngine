#pragma once

#include "Renderer/Public/Viewport/ViewportContracts.h"

class FrameGraph;
struct RenderFrameGraphResources;

void AddLightingCompositePass(FrameGraph& graph, RenderViewportExtent sceneExtent, const RenderFrameGraphResources& resources);
