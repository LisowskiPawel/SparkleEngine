// Imports the scene for ray queries and records the acceleration structure build.

#pragma once

#include "FrameGraph/FrameGraphResourceHandle.h"

class FrameGraph;
class RayTracingScene;
struct GpuSceneHitGeometryBufferViews;
struct RenderFrame;

struct RayTracingHitBuffers final
{
	FrameGraphBufferHandle Vertices;
	FrameGraphBufferHandle Indices;
	FrameGraphBufferHandle Instances;
	FrameGraphBufferHandle SkinInfluences;
};

FrameGraphAccelerationStructureHandle RegisterSceneTlas(FrameGraph& graph, const RenderFrame& frame);
RayTracingHitBuffers RegisterRayTracingHitBuffers(FrameGraph& graph, const GpuSceneHitGeometryBufferViews& hits);
void AddRayTracingScenePass(FrameGraph& graph, const RenderFrame& frame, RayTracingScene& rayTracingScene);
