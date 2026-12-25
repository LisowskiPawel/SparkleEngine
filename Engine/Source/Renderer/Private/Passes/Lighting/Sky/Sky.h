#pragma once

#include "Renderer/Public/Viewport/ViewportContracts.h"

class FrameGraph;
struct RenderFrame;
struct RenderFrameGraphResources;

void AddSkyPass(FrameGraph& graph, const RenderFrame& frame, RenderViewportExtent sceneExtent, const RenderFrameGraphResources& resources);
