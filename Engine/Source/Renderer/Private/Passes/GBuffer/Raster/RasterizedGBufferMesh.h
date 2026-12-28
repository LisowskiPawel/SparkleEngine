// Rasterizes the meshes the view sees into the GBuffer.

#pragma once

class FrameGraph;
class GpuMeshCache;
struct GBufferTextures;
struct RenderFrame;
struct SceneGraphResources;

void AddRasterizedGBufferMeshPass(FrameGraph& graph, const RenderFrame& frame, const GpuMeshCache& gpuMeshCache, const SceneGraphResources& scene, const GBufferTextures& gbuffer);
