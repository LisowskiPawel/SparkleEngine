// Describes ray-tracing geometry, instances and limits independent of the API.

#pragma once

#include "RHI/Public/Resources/RhiResourceDesc.h"
#include "RHI/Public/Resources/RhiResourceHandles.h"

#include <array>
#include <cstdint>

inline constexpr std::uint32_t kRhiRayTracingMaxInstanceId = 0x00FFFFFFu;
inline constexpr std::uint32_t kRhiRayTracingMaxPayloadSizeInBytes = 128;

enum class RhiRayTracingAccelerationStructureType : std::uint8_t
{
	BottomLevel,
	TopLevel,
};

struct RhiRayTracingBufferBinding
{
	RhiResourceHandle Resource = {};
	std::uint64_t OffsetInBytes = 0;
};

struct RhiRayTracingGeometryDesc
{
	RhiRayTracingBufferBinding VertexBuffer = {};
	std::uint32_t VertexStrideInBytes = 0;
	std::uint32_t VertexCount = 0;
	RhiRayTracingBufferBinding IndexBuffer = {};
	std::uint32_t IndexCount = 0;
	RhiIndexFormat IndexFormat = RhiIndexFormat::UInt32;
	bool bOpaque = true;
};

struct RhiRayTracingAccelerationStructurePrebuildInfo
{
	std::uint64_t ResultDataMaxSizeInBytes = 0;
	std::uint64_t ScratchDataSizeInBytes = 0;
	std::uint64_t UpdateScratchDataSizeInBytes = 0;
};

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
	ForceNonOpaque = 1 << 3,
};

constexpr RhiTlasBuildFlags operator|(RhiTlasBuildFlags lhs, RhiTlasBuildFlags rhs) noexcept
{
	auto rhiTlasBuildFlags = static_cast<RhiTlasBuildFlags>(static_cast<std::uint8_t>(lhs) | static_cast<std::uint8_t>(rhs));
	return rhiTlasBuildFlags;
}

constexpr bool HasFlag(RhiTlasBuildFlags flags, RhiTlasBuildFlags flag) noexcept
{
	const bool bFlag = (static_cast<std::uint8_t>(flags) & static_cast<std::uint8_t>(flag)) != 0;
	return bFlag;
}

constexpr RhiRayTracingInstanceFlags operator|(RhiRayTracingInstanceFlags lhs, RhiRayTracingInstanceFlags rhs) noexcept
{
	auto rhiRayTracingInstanceFlags = static_cast<RhiRayTracingInstanceFlags>(static_cast<std::uint8_t>(lhs) | static_cast<std::uint8_t>(rhs));
	return rhiRayTracingInstanceFlags;
}

constexpr bool HasFlag(RhiRayTracingInstanceFlags flags, RhiRayTracingInstanceFlags flag) noexcept
{
	const bool bFlag = (static_cast<std::uint8_t>(flags) & static_cast<std::uint8_t>(flag)) != 0;
	return bFlag;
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

struct RhiRayTracingCapabilities
{
	bool bSupportsAccelerationStructure = false;
	bool bSupportsInlineRayQuery = false;
	bool bSupportsRayTracingPipeline = false;
	std::uint32_t MaxTraceRecursionDepth = 0;
	std::uint32_t MaxRayPayloadSizeInBytes = 0;
	std::uint32_t MaxRayAttributeSizeInBytes = 0;
	std::uint32_t ShaderGroupHandleSizeInBytes = 0;
	std::uint32_t ShaderTableAlignmentInBytes = 0;
	std::uint32_t ShaderTableRecordAlignmentInBytes = 0;
	std::uint32_t MaxShaderTableRecordStrideInBytes = 0;
	std::uint64_t AccelerationStructureByteAlignment = 0;
	std::uint64_t ScratchBufferByteAlignment = 0;
};
