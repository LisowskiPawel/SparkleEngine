#pragma once

struct RenderFrame;

#include "Passes/RenderFrameGraphResources.h"
#include "Renderer/Public/Viewport/ViewportContracts.h"

class FrameGraph;
class GpuMeshCache;
class RenderRayTracingScene;

void AddGBufferPasses(
	FrameGraph& graph,
	const RenderFrame& frame,
	RenderViewportExtent sceneExtent,
	GpuMeshCache& gpuMeshCache,
	RenderRayTracingScene& rayTracingScene,
	RenderFrameGraphResources& resources);
