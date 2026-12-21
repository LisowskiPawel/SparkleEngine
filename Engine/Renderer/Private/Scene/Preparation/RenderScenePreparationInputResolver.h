#pragma once

class GpuMeshCache;
class RenderScene;
class TextureCache;
struct PreparedRenderScene;

void ResolveRenderScenePreparationInputs(RenderScene& scene, const GpuMeshCache& gpuMeshCache, const TextureCache& textureCache, PreparedRenderScene& output);
