#pragma once

#include <DirectXMath.h>

#include <cstddef>
#include <cstdint>
#include <type_traits>

namespace RayTracingHitData
{
	inline constexpr std::uint32_t InstanceFlagValid = 1u << 0u;
	inline constexpr std::uint32_t InstanceFlagTwoSided = 1u << 2u;
}

struct RayTracingHitVertex
{
	DirectX::XMFLOAT3 Position = {};
	DirectX::XMFLOAT3 Normal = {};
	DirectX::XMFLOAT4 Tangent = {1.0f, 0.0f, 0.0f, 1.0f};
	DirectX::XMFLOAT2 TexCoord0 = {};
	DirectX::XMFLOAT4 Color = {1.0f, 1.0f, 1.0f, 1.0f};
};

static_assert(std::is_standard_layout_v<RayTracingHitVertex>, "RayTracingHitVertex must be standard-layout");
static_assert(std::is_trivially_copyable_v<RayTracingHitVertex>, "RayTracingHitVertex must be trivially copyable");
static_assert(sizeof(RayTracingHitVertex) == 64, "RayTracingHitVertex must match the shader layout");

struct RayTracingHitInstance
{
	std::uint32_t FirstVertex = 0u;
	std::uint32_t FirstIndex = 0u;
	std::uint32_t IndexCount = 0u;
	std::uint32_t MaterialSlot = 0u;
	std::uint32_t Flags = 0u;
};

static_assert(std::is_standard_layout_v<RayTracingHitInstance>, "RayTracingHitInstance must be standard-layout");
static_assert(std::is_trivially_copyable_v<RayTracingHitInstance>, "RayTracingHitInstance must be trivially copyable");
static_assert(sizeof(RayTracingHitInstance) == 20, "RayTracingHitInstance must match the shader layout");
static_assert(offsetof(RayTracingHitInstance, FirstVertex) == 0);
static_assert(offsetof(RayTracingHitInstance, FirstIndex) == 4);
static_assert(offsetof(RayTracingHitInstance, IndexCount) == 8);
static_assert(offsetof(RayTracingHitInstance, MaterialSlot) == 12);
static_assert(offsetof(RayTracingHitInstance, Flags) == 16);
