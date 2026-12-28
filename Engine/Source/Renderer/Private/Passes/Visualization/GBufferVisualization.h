// Shows one GBuffer channel as the scene color, for the GBuffer view modes.

#pragma once

#include "FrameGraph/FrameGraphResourceHandle.h"

class FrameGraph;
struct GBufferTextures;
struct RenderFrame;

void AddGBufferVisualizationPass(FrameGraph& graph, const RenderFrame& frame, const GBufferTextures& gbuffer, FrameGraphTextureHandle sceneColor);
