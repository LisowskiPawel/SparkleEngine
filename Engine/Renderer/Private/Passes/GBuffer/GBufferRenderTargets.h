#pragma once

#include "Renderer/Public/Settings/EngineRenderingRayTracingTypes.h"
#include "Renderer/Public/Viewport/ViewportContracts.h"

class FrameGraph;
struct RenderFrameGraphResources;

void CreateGBufferRenderTargets(FrameGraph& graph, RenderViewportExtent sceneExtent, GBufferAlgorithm algorithm, RenderFrameGraphResources& resources);
