#pragma once

#include "FrameGraph/FrameGraphResourceHandle.h"

class FrameGraph;
struct GpuSceneBuffers;

struct RenderSceneGpuLightingResources final
{
	FrameGraphBufferHandle DirectionalLights = {};
	FrameGraphBufferHandle PointLights = {};
	FrameGraphBufferHandle SpotLights = {};
	FrameGraphBufferHandle RectLights = {};
};

struct RenderSceneGpuGeometryResources final
{
	FrameGraphBufferHandle MeshInstances = {};
	FrameGraphBufferHandle MeshInstanceSlots = {};
	FrameGraphBufferHandle JointMatrices = {};
	FrameGraphBufferHandle PreviousJointMatrices = {};
};

struct RenderSceneGpuRayTracingResources final
{
	FrameGraphBufferHandle Vertices = {};
	FrameGraphBufferHandle SkinInfluences = {};
	FrameGraphBufferHandle Indices = {};
	FrameGraphBufferHandle Instances = {};
};

struct RenderSceneGpuResources final
{
	RenderSceneGpuLightingResources Lighting = {};
	RenderSceneGpuGeometryResources Geometry = {};
	FrameGraphBufferHandle Materials = {};
	RenderSceneGpuRayTracingResources RayTracing = {};
};

RenderSceneGpuResources ImportRenderSceneGpuResources(FrameGraph& graph, const GpuSceneBuffers& sceneGpuBindings);
