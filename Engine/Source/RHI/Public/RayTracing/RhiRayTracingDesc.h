#pragma once

#include <cstdint>
#include "RHI/Public/RayTracing/RhiAccelerationStructureDesc.h"
#include "RHI/Public/RayTracing/RhiTlasDesc.h"

inline constexpr std::uint32_t kRhiRayTracingMaxPayloadSizeInBytes = 128;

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
