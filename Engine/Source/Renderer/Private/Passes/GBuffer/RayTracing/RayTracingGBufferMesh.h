// Fills the GBuffer by tracing one primary ray per pixel against the scene.

#pragma once

class FrameGraph;
class RayTracingScene;
struct GBufferTextures;
struct RenderFrame;

void AddRayTracingGBufferMeshPass(FrameGraph& graph, const RenderFrame& frame, const RayTracingScene& rayTracingScene, const GBufferTextures& gbuffer);
