#pragma once

#include "ShaderData/RayTracingHitData.h"
#include "ShaderData/MeshInstanceShaderData.h"

#include <cstdint>
#include <vector>

struct RenderGpuRayTracingPayloads final
{
	std::vector<VertexData> Vertices;
	std::vector<VertexSkinInfluenceData> SkinInfluences;
	std::vector<std::uint32_t> Indices;
	std::vector<RayTracingHitInstance> Instances;
};
