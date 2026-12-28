// Brings the scene's GPU buffers into a frame graph so passes can declare what they read.

#pragma once

#include "FrameGraph/FrameGraphResourceHandle.h"

class FrameGraph;
struct GpuSceneBuffers;

struct GpuSceneLightBufferHandles final
{
	FrameGraphBufferHandle DirectionalLights = {};
	FrameGraphBufferHandle PointLights = {};
	FrameGraphBufferHandle SpotLights = {};
	FrameGraphBufferHandle RectLights = {};
};

struct GpuSceneInstanceBufferHandles final
{
	FrameGraphBufferHandle MeshInstances = {};
	FrameGraphBufferHandle MeshInstanceSlots = {};
	FrameGraphBufferHandle JointMatrices = {};
	FrameGraphBufferHandle PreviousJointMatrices = {};
};

struct GpuSceneHitGeometryBufferHandles final
{
	FrameGraphBufferHandle Vertices = {};
	FrameGraphBufferHandle SkinInfluences = {};
	FrameGraphBufferHandle Indices = {};
	FrameGraphBufferHandle Instances = {};
};

struct GpuSceneEmissiveTriangleBufferHandles final
{
	FrameGraphBufferHandle Sources = {};
	FrameGraphBufferHandle Offsets = {};
};

struct GpuSceneFrameGraphBuffers final
{
	GpuSceneLightBufferHandles Lighting = {};
	GpuSceneInstanceBufferHandles Geometry = {};
	FrameGraphBufferHandle Materials = {};
	GpuSceneHitGeometryBufferHandles RayTracing = {};
	GpuSceneEmissiveTriangleBufferHandles EmissiveTriangles = {};
};

GpuSceneFrameGraphBuffers ImportGpuSceneBuffers(FrameGraph& graph, const GpuSceneBuffers& buffers);
