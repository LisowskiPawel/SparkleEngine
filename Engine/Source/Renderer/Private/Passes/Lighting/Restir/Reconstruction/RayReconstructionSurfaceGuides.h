#pragma once

#include "Renderer/Public/Viewport/ViewportContracts.h"

class FrameGraph;
struct RenderFrame;
struct RenderFrameGraphResources;

void AddRayReconstructionSurfaceGuidesPass(FrameGraph& graph, const RenderFrame& frame, RenderViewportExtent sceneExtent, RenderFrameGraphResources& resources);
