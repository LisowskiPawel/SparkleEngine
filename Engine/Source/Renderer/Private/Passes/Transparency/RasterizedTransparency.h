// Draws the transparent meshes from back to front and blends them over the lit image.

#pragma once

#include "FrameGraph/FrameGraphResourceHandle.h"

class FrameGraph;
class GpuMeshCache;
struct EmissiveTriangleLightHandles;
struct GBufferTextures;
struct RenderFrame;
struct SceneGraphResources;

void AddRasterizedTransparencyPass(
	FrameGraph& graph,
	const RenderFrame& frame,
	const GpuMeshCache& gpuMeshCache,
	const SceneGraphResources& scene,
	const EmissiveTriangleLightHandles& emissiveTriangles,
	const GBufferTextures& gbuffer,
	FrameGraphTextureHandle sceneColor);
