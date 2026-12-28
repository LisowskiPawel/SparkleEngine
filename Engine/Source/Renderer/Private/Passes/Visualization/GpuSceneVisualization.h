// Colors each pixel by the GPU scene instance it shows, for the instance view mode.

#pragma once

#include "FrameGraph/FrameGraphResourceHandle.h"
#include "Renderer/Public/Viewport/ViewportContracts.h"

class FrameGraph;

void AddGpuSceneVisualizationPass(FrameGraph& graph, RenderViewportExtent sceneExtent, FrameGraphTextureHandle instanceIdentity, FrameGraphTextureHandle sceneColor);
