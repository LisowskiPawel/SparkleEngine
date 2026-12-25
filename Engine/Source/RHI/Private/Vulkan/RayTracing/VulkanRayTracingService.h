#pragma once

#include "RHI/Public/RayTracing/RhiRayTracingService.h"

#include <cstdint>
#include <memory>
#include <string_view>

class VulkanGpuMemoryAllocator;
class VulkanDevice;

class VulkanRayTracingService final : public RhiRayTracingService
{
public:
	VulkanRayTracingService(VulkanDevice& device, VulkanGpuMemoryAllocator& memoryAllocator) noexcept;

	RhiRayTracingAccelerationStructurePrebuildInfo GetBlasPrebuildInfo(const RhiRayTracingGeometryDesc& geometry) const noexcept override;
	RhiRayTracingAccelerationStructurePrebuildInfo GetTlasPrebuildInfo(std::uint32_t instanceCount, RhiTlasBuildFlags buildFlags) const noexcept override;
	RhiOwnedResourceHandle CreateRayTracingScratchBuffer(std::uint64_t sizeInBytes, std::wstring_view debugName) override;
	RhiOwnedResourceHandle CreateRayTracingAccelerationStructureBuffer(std::uint64_t sizeInBytes, RhiRayTracingAccelerationStructureType type, std::wstring_view debugName) override;
	std::unique_ptr<RhiRayTracingShaderTable> CreateRayTracingShaderTable(const RhiRayTracingShaderTableDesc& desc) override;

private:
	VulkanDevice& m_device;
	VulkanGpuMemoryAllocator& m_memoryAllocator;
};
