// Gives sky pixels the motion the camera's rotation causes, so temporal passes can reproject them.

#pragma once

class FrameGraph;
struct GBufferTextures;
struct RenderFrame;

void AddSkyMotionVectorPass(FrameGraph& graph, const RenderFrame& frame, const GBufferTextures& gbuffer);
