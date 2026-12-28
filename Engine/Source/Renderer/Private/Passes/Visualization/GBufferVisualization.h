// Shows one GBuffer channel as the scene color, for the GBuffer view modes.

#pragma once

#include "FrameGraph/FrameGraphResourceHandle.h"

class FrameGraph;
struct GBufferTextures;
struct RenderView;

void AddGBufferVisualizationPass(FrameGraph& graph, const RenderView& view, const GBufferTextures& gbuffer, FrameGraphTextureHandle sceneColor);
