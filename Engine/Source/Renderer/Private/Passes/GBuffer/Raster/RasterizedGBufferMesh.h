// Rasterizes the meshes the view sees into the GBuffer.

#pragma once

class FrameGraph;
class GpuMeshCache;
struct GBufferTextures;
struct RenderFrame;

void AddRasterizedGBufferMeshPass(FrameGraph& graph, const RenderFrame& frame, const GpuMeshCache& gpuMeshCache, const GBufferTextures& gbuffer);
