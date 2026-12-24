#pragma once

#include "Renderer/Public/Viewport/ViewportContracts.h"

class FrameGraph;
struct RenderFrameGraphResources;

void CreateDirectShadowSignalResources(FrameGraph& graph, RenderViewportExtent sceneExtent, RenderFrameGraphResources& resources);
