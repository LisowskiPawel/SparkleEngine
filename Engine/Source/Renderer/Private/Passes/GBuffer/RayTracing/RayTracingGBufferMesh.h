#pragma once

struct RenderFrame;

#include "Renderer/Public/Viewport/ViewportContracts.h"

class FrameGraph;
class RayTracingScene;
struct RenderFrameGraphResources;

void AddRayTracingGBufferMeshPass(FrameGraph& graph, const RenderFrame& frame, RenderViewportExtent sceneExtent, RayTracingScene& rayTracingScene, const RenderFrameGraphResources& resources);
