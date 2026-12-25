#pragma once

struct RenderFrame;

#include "Renderer/Public/Viewport/ViewportContracts.h"

class FrameGraph;
class RayTracingScene;
struct RenderFrameGraphResources;

void AddDirectShadowSignalPass(FrameGraph& graph, const RenderFrame& frame, RenderViewportExtent sceneExtent, RayTracingScene& rayTracingScene, RenderFrameGraphResources& resources);
