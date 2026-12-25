#pragma once

struct RenderFrame;

#include "Passes/RenderFrameGraphResources.h"
#include "Renderer/Public/Viewport/ViewportContracts.h"

class FrameGraph;
class GpuMeshCache;
class RayTracingScene;

void AddGBufferPasses(
	FrameGraph& graph,
	const RenderFrame& frame,
	RenderViewportExtent sceneExtent,
	GpuMeshCache& gpuMeshCache,
	RayTracingScene& rayTracingScene,
	RenderFrameGraphResources& resources);
