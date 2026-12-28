// Blends the transparent surfaces of the scene over the lit image.

#pragma once

#include "FrameGraph/FrameGraphResourceHandle.h"

class FrameGraph;
class GpuMeshCache;
struct EmissiveTriangleLightHandles;
struct GBufferTextures;
struct RenderFrame;
struct SceneGraphResources;

// Finds the surfaces the way the G-buffer found the opaque ones: by rasterizing them or by tracing camera rays.
// Returns the image without them, or an invalid handle when the view has none.
FrameGraphTextureHandle AddTransparencyPass(
	FrameGraph& graph,
	const RenderFrame& frame,
	const GpuMeshCache& gpuMeshCache,
	const SceneGraphResources& scene,
	const EmissiveTriangleLightHandles& emissiveTriangles,
	const GBufferTextures& gbuffer,
	FrameGraphTextureHandle sceneColor);
