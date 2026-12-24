#pragma once

#include "Renderer/Public/Viewport/ViewportContracts.h"

class FrameGraph;
struct RenderFrameGraphResources;

void AddGpuSceneVisualizationPass(FrameGraph& graph, RenderViewportExtent sceneExtent, const RenderFrameGraphResources& resources);
