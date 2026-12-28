// Derives linear scene depth from the GBuffer's device depth.

#pragma once

class FrameGraph;
struct GBufferTextures;
struct RenderView;

void AddSceneDepthPass(FrameGraph& graph, const RenderView& view, const GBufferTextures& gbuffer);
