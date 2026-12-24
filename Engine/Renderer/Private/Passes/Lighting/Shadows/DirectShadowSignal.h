#pragma once

struct RenderFrame;

#include "Renderer/Public/Viewport/ViewportContracts.h"

class FrameGraph;
class RenderRayTracingScene;
struct RenderFrameGraphResources;

void AddDirectShadowSignalPass(FrameGraph& graph, const RenderFrame& frame, RenderViewportExtent sceneExtent, RenderRayTracingScene& rayTracingScene, RenderFrameGraphResources& resources);
