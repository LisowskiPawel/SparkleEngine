// What a ray-tracing hit shader needs to find the geometry it struck.

#pragma once

#include "Assets/Public/Scene/Meshes/MeshData.h"

#include <cstddef>
#include <cstdint>
#include <type_traits>

// The structured buffer in RayTracingHitData.hlsli reads cooked mesh vertices directly.
static_assert(std::is_standard_layout_v<VertexData>);
static_assert(sizeof(VertexData) == 64);
static_assert(offsetof(VertexData, position) == 0);
static_assert(offsetof(VertexData, uv) == 12);
static_assert(offsetof(VertexData, color) == 20);
static_assert(offsetof(VertexData, normal) == 36);
static_assert(offsetof(VertexData, tangent) == 48);

struct RayTracingHitInstance
{
	std::uint32_t FirstVertex = 0u;
	std::uint32_t FirstIndex = 0u;
};

static_assert(std::is_standard_layout_v<RayTracingHitInstance>, "RayTracingHitInstance must be standard-layout");
static_assert(std::is_trivially_copyable_v<RayTracingHitInstance>, "RayTracingHitInstance must be trivially copyable");
static_assert(sizeof(RayTracingHitInstance) == 8, "RayTracingHitInstance must match the shader layout");
static_assert(offsetof(RayTracingHitInstance, FirstVertex) == 0);
static_assert(offsetof(RayTracingHitInstance, FirstIndex) == 4);
