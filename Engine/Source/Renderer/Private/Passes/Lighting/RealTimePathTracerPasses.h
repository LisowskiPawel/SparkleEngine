#pragma once

struct RenderFrame;

class FrameGraph;
class GpuMeshCache;
class RayTracingScene;
struct RenderFrameGraphResources;
struct RenderFrameGraphSettings;

void AddRealTimePathTracerPasses(
	FrameGraph& graph,
	const RenderFrame& frame,
	const RenderFrameGraphSettings& settings,
	RayTracingScene& rayTracingScene,
	GpuMeshCache& gpuMeshCache,
	RenderFrameGraphResources& resources);
