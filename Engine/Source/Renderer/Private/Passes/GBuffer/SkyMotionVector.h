// Gives sky pixels the motion the camera's rotation causes, so temporal passes can reproject them.

#pragma once

class FrameGraph;
struct GBufferTextures;
struct RenderSky;
struct RenderView;

void AddSkyMotionVectorPass(FrameGraph& graph, const RenderView& view, const RenderSky& sky, const GBufferTextures& gbuffer);
