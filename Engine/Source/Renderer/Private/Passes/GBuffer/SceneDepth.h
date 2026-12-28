// Derives linear scene depth from the GBuffer's device depth.

#pragma once

class FrameGraph;
struct GBufferTextures;
struct RenderFrame;

void AddSceneDepthPass(FrameGraph& graph, const RenderFrame& frame, const GBufferTextures& gbuffer);
