#pragma once

struct RenderFrame;

#include "Passes/RenderFrameGraphResources.h"
#include "Renderer/Public/Viewport/ViewportContracts.h"

class FrameGraph;
class RenderRayTracingScene;

void AddRestirDirectLightingPasses(FrameGraph& graph, const RenderFrame& frame, RenderViewportExtent sceneExtent, RenderRayTracingScene& rayTracingScene, RenderFrameGraphResources& resources);
