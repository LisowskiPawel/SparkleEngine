#pragma once

#include "RHI/Public/Resources/RhiResourceHandles.h"
#include "ShaderData/SceneLightingUniformData.h"

#include <cstdint>

class OwnedStructuredBuffer;

struct RenderSceneGpuBufferBinding final
{
	RhiOwnedResourceHandle Resource = {};
	std::uint64_t SizeInBytes = 0;
	std::uint32_t StrideInBytes = 0;

	static RenderSceneGpuBufferBinding FromBuffer(const OwnedStructuredBuffer& buffer) noexcept;
	bool IsValid() const noexcept;
	explicit operator bool() const noexcept;
};

struct RenderSceneGpuLightingBindings final
{
	SceneLightingUniformData Uniform = {};
	RenderSceneGpuBufferBinding DirectionalLights;
	RenderSceneGpuBufferBinding PointLights;
	RenderSceneGpuBufferBinding SpotLights;
	RenderSceneGpuBufferBinding RectLights;
};

struct RenderSceneGpuGeometryBindings final
{
	RenderSceneGpuBufferBinding MeshInstances;
	RenderSceneGpuBufferBinding MeshInstanceSlots;
	RenderSceneGpuBufferBinding JointMatrices;
	RenderSceneGpuBufferBinding PreviousJointMatrices;

	bool HasMeshInstanceBuffers() const noexcept;
	bool HasSkinningBuffers() const noexcept;
};

struct RenderSceneGpuRayTracingBindings final
{
	RenderSceneGpuBufferBinding Vertices;
	RenderSceneGpuBufferBinding SkinInfluences;
	RenderSceneGpuBufferBinding Indices;
	RenderSceneGpuBufferBinding Instances;
	bool bHasHitInstances = false;
};

struct RenderSceneGpuBindings final
{
	RenderSceneGpuLightingBindings Lighting = {};
	RenderSceneGpuGeometryBindings Geometry = {};
	RenderSceneGpuBufferBinding Materials;
	RenderSceneGpuRayTracingBindings RayTracing = {};
};
