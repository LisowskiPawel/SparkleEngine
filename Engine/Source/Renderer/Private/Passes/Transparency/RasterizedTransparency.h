// Draws the transparent meshes from back to front and blends them over the lit image.

#pragma once

#include "FrameGraph/FrameGraphResourceHandle.h"

class FrameGraph;
class GpuMeshCache;
struct GBufferTextures;
struct RenderFrame;

void AddRasterizedTransparencyPass(FrameGraph& graph, const RenderFrame& frame, const GpuMeshCache& gpuMeshCache, const GBufferTextures& gbuffer, FrameGraphTextureHandle sceneColor);
