#pragma once

struct RenderFrame;

class FrameGraph;
class GpuMeshCache;
class RenderRayTracingScene;
struct RenderFrameGraphResources;
struct RenderFrameGraphSettings;

void AddRealTimePathTracerPasses(
	FrameGraph& graph,
	const RenderFrame& frame,
	const RenderFrameGraphSettings& settings,
	RenderRayTracingScene& rayTracingScene,
	GpuMeshCache& gpuMeshCache,
	RenderFrameGraphResources& resources);
