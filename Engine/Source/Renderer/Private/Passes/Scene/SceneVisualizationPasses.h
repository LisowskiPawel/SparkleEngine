#pragma once

struct RenderFrame;

#include "Renderer/Public/Viewport/ViewportContracts.h"

class FrameGraph;
struct RenderFrameGraphResources;

void AddSceneVisualizationPasses(FrameGraph& graph, const RenderFrame& frame, RenderViewportExtent sceneExtent, RenderFrameGraphResources& resources);
