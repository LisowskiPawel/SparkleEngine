// Gathers the hit geometry of every mesh instance of a frame into the arrays the hit buffers upload.

#pragma once

#include "ShaderData/MeshInstanceShaderData.h"
#include "ShaderData/RayTracingHitData.h"

#include <cstdint>
#include <span>
#include <vector>

class GpuMeshCache;
struct MeshInstance;

struct RayTracingHitGeometry final
{
	std::vector<VertexData> Vertices;
	std::vector<VertexSkinInfluenceData> SkinInfluences;
	std::vector<std::uint32_t> Indices;

	// One row per object slot: where that instance's mesh starts in the vertex and index arrays.
	std::vector<RayTracingHitInstance> Instances;
};

RayTracingHitGeometry BuildRayTracingHitGeometry(std::span<const MeshInstance> meshInstances, const GpuMeshCache& meshes);
