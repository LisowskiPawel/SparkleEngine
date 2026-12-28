// Where a frame finds the scene on the GPU: one view for each buffer.

#pragma once

#include "Resources/OwnedStructuredBuffer.h"
#include "ShaderData/SceneLightingUniformData.h"

#include <cstdint>

struct GpuSceneLightBufferViews final
{
	SceneLightingUniformData Uniform = {};
	StructuredBufferView DirectionalLights;
	StructuredBufferView PointLights;
	StructuredBufferView SpotLights;
	StructuredBufferView RectLights;
};

struct GpuSceneInstanceBufferViews final
{
	StructuredBufferView MeshInstances;
	StructuredBufferView MeshInstanceSlots;
	StructuredBufferView JointMatrices;
	StructuredBufferView PreviousJointMatrices;
};

struct GpuSceneHitGeometryBufferViews final
{
	StructuredBufferView Vertices;
	StructuredBufferView SkinInfluences;
	StructuredBufferView Indices;
	StructuredBufferView Instances;
};

struct GpuSceneEmissiveTriangleBufferViews final
{
	StructuredBufferView Sources;
	StructuredBufferView Offsets;
	std::uint32_t TriangleCount = 0u;
};

struct GpuSceneBuffers final
{
	GpuSceneLightBufferViews Lighting = {};
	GpuSceneInstanceBufferViews Geometry = {};
	StructuredBufferView Materials;
	GpuSceneHitGeometryBufferViews RayTracing = {};
	GpuSceneEmissiveTriangleBufferViews EmissiveTriangles = {};
};
