// Traces the camera rays through the transparent surfaces in front of the opaque scene.

#pragma once

#include "FrameGraph/FrameGraphResourceHandle.h"

class FrameGraph;
struct GBufferTextures;
struct RenderFrame;

void AddRayTracedTransparencyPass(FrameGraph& graph, const RenderFrame& frame, const GBufferTextures& gbuffer, FrameGraphTextureHandle sceneColor);
