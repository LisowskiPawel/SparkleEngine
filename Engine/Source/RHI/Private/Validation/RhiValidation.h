// Checks descriptions against the engine's rules before a backend sees them, so every API rejects the same mistakes.

#pragma once

#include "RHI/Public/Core/RhiCapabilities.h"
#include "RHI/Public/Pipeline/RhiPipelineDesc.h"
#include "RHI/Public/RayTracing/RhiAccelerationStructureDesc.h"
#include "RHI/Public/RayTracing/RhiRayTracingPipelineDesc.h"
#include "RHI/Public/Resources/RhiResourceDesc.h"
#include "RHI/Public/Resources/RhiResourceView.h"

#include <cstdint>
#include <span>

namespace RhiValidation
{
	bool IsTextureResourceDescUsable(const RhiCapabilities& capabilities, const RhiTextureResourceDesc& desc) noexcept;
	bool IsResourceViewDescUsable(const RhiResourceViewDesc& desc) noexcept;
	bool IsRayTracingGeometryDescUsable(const RhiRayTracingGeometryDesc& geometry) noexcept;
	bool IsRayTracingInstanceListUsable(std::span<const RhiRayTracingInstanceDesc> instances) noexcept;
	bool IsRayTracingBufferSizeUsable(std::uint64_t sizeInBytes, std::uint64_t alignmentInBytes) noexcept;
	void ValidateGraphicsPipelineDesc(const RhiGraphicsPipelineDesc& desc);
	void ValidateComputePipelineDesc(const RhiComputePipelineDesc& desc);
	void ValidateRayTracingPipelineDesc(const RhiRayTracingPipelineDesc& desc);
	void ValidateRayTracingShaderTableDesc(const RhiRayTracingShaderTableDesc& desc);
	void ValidateTraceRaysDesc(const RhiTraceRaysDesc& desc, RhiQueueType queueType, const RhiRayTracingPipeline* boundPipeline) noexcept;
}
