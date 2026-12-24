#pragma once

struct RenderFrame;

class FrameGraph;
class GpuMeshCache;
struct RenderFrameGraphResources;

void AddRasterizedGBufferMeshPass(FrameGraph& graph, const RenderFrame& frame, GpuMeshCache& gpuMeshCache, const RenderFrameGraphResources& resources);
