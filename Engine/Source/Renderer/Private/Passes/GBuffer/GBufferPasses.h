// The GBuffer stage: fills the surface description of what the camera sees, with the configured algorithm.

#pragma once

#include "Passes/GBuffer/GBufferResources.h"

class GpuMeshCache;
class RayTracingScene;
struct RenderFrame;
struct SceneGraphResources;

GBufferTextures AddGBufferPasses(FrameGraph& graph, const RenderFrame& frame, const GpuMeshCache& gpuMeshCache, const RayTracingScene& rayTracingScene, const SceneGraphResources& scene);
