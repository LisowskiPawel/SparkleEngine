#pragma once

struct RenderFrame;

#include "Renderer/Public/Viewport/ViewportContracts.h"

class FrameGraph;
class RenderRayTracingScene;
struct RenderFrameGraphResources;

void AddRayTracingGBufferMeshPass(FrameGraph& graph, const RenderFrame& frame, RenderViewportExtent sceneExtent, RenderRayTracingScene& rayTracingScene, const RenderFrameGraphResources& resources);
