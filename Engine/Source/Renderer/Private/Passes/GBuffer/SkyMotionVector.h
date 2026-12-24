#pragma once

struct RenderFrame;

#include "Renderer/Public/Viewport/ViewportContracts.h"

class FrameGraph;
struct RenderFrameGraphResources;

void AddSkyMotionVectorPass(FrameGraph& graph, const RenderFrame& frame, RenderViewportExtent sceneExtent, const RenderFrameGraphResources& resources);
