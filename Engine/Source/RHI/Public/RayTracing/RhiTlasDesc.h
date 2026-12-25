#pragma once

#include "RHI/Public/RayTracing/RhiAccelerationStructureDesc.h"

#include <array>
#include <cstdint>

enum class RhiTlasBuildFlags : std::uint8_t
{
	None = 0,
	AllowUpdate = 1 << 0,
};

enum class RhiTlasBuildMode : std::uint8_t
{
	Build,
	BuildAllowUpdate,
	Update,
};

// The bits match the DXR and Vulkan instance flags.
enum class RhiRayTracingInstanceFlags : std::uint8_t
{
	None = 0,
	TriangleFacingCullDisable = 1 << 0,
	ForceOpaque = 1 << 2,
	ForceNonOpaque = 1 << 3,
};

constexpr RhiTlasBuildFlags operator|(RhiTlasBuildFlags lhs, RhiTlasBuildFlags rhs) noexcept
{
	return static_cast<RhiTlasBuildFlags>(static_cast<std::uint8_t>(lhs) | static_cast<std::uint8_t>(rhs));
}

constexpr bool HasFlag(RhiTlasBuildFlags flags, RhiTlasBuildFlags flag) noexcept
{
	return (static_cast<std::uint8_t>(flags) & static_cast<std::uint8_t>(flag)) != 0;
}

constexpr RhiRayTracingInstanceFlags operator|(RhiRayTracingInstanceFlags lhs, RhiRayTracingInstanceFlags rhs) noexcept
{
	return static_cast<RhiRayTracingInstanceFlags>(static_cast<std::uint8_t>(lhs) | static_cast<std::uint8_t>(rhs));
}

constexpr bool HasFlag(RhiRayTracingInstanceFlags flags, RhiRayTracingInstanceFlags flag) noexcept
{
	return (static_cast<std::uint8_t>(flags) & static_cast<std::uint8_t>(flag)) != 0;
}

// Matches the shared DXR and Vulkan instance layout, so both backends upload it unchanged.
struct RhiRayTracingInstanceDesc
{
	std::array<float, 12> Transform = {1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f};
	std::uint32_t InstanceID : 24 = 0;
	std::uint32_t InstanceMask : 8 = 0xFF;
	std::uint32_t InstanceContributionToHitGroupIndex : 24 = 0;
	std::uint32_t Flags : 8 = static_cast<std::uint32_t>(RhiRayTracingInstanceFlags::TriangleFacingCullDisable);
	RhiGpuVirtualAddress AccelerationStructure = 0;
};
