#pragma once

#include "RHI/Public/Resources/RhiResourceHandles.h"
#include "ShaderData/SceneLightingUniformData.h"

#include <cstdint>

class OwnedStructuredBuffer;

struct GpuSceneBufferView final
{
	RhiOwnedResourceHandle Resource = {};
	std::uint64_t SizeInBytes = 0;
	std::uint32_t StrideInBytes = 0;

	static GpuSceneBufferView FromBuffer(const OwnedStructuredBuffer& buffer) noexcept;
	bool IsValid() const noexcept;
	explicit operator bool() const noexcept;
};

struct RenderSceneGpuLightingBindings final
{
	SceneLightingUniformData Uniform = {};
	GpuSceneBufferView DirectionalLights;
	GpuSceneBufferView PointLights;
	GpuSceneBufferView SpotLights;
	GpuSceneBufferView RectLights;
};

struct RenderSceneGpuGeometryBindings final
{
	GpuSceneBufferView MeshInstances;
	GpuSceneBufferView MeshInstanceSlots;
	GpuSceneBufferView JointMatrices;
	GpuSceneBufferView PreviousJointMatrices;

	bool HasSkinningBuffers() const noexcept;
};

struct RenderSceneGpuRayTracingBindings final
{
	GpuSceneBufferView Vertices;
	GpuSceneBufferView SkinInfluences;
	GpuSceneBufferView Indices;
	GpuSceneBufferView Instances;
};

struct GpuSceneBuffers final
{
	RenderSceneGpuLightingBindings Lighting = {};
	RenderSceneGpuGeometryBindings Geometry = {};
	GpuSceneBufferView Materials;
	RenderSceneGpuRayTracingBindings RayTracing = {};
};
