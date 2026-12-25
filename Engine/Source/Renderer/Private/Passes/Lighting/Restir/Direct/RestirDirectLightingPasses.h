#pragma once

struct RenderFrame;

#include "Passes/RenderFrameGraphResources.h"
#include "Renderer/Public/Viewport/ViewportContracts.h"

class FrameGraph;
class RayTracingScene;

void AddRestirDirectLightingPasses(FrameGraph& graph, const RenderFrame& frame, RenderViewportExtent sceneExtent, RayTracingScene& rayTracingScene, RenderFrameGraphResources& resources);
