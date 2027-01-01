// Sizes and creates Vulkan acceleration structures and their scratch memory.

#pragma once

#include "RHI/Public/RayTracing/RhiAccelerationStructureAllocator.h"

class VulkanDevice;
class VulkanGpuMemoryAllocator;

class VulkanAccelerationStructureAllocator final : public RhiAccelerationStructureAllocator
{
public:
	VulkanAccelerationStructureAllocator(VulkanDevice& device, VulkanGpuMemoryAllocator& memoryAllocator, const RhiCapabilities& capabilities) noexcept;

private:
	RhiRayTracingAccelerationStructurePrebuildInfo QueryBlasSizes(const RhiRayTracingGeometryDesc& geometry) const noexcept override;
	RhiRayTracingAccelerationStructurePrebuildInfo QueryTlasSizes(std::uint32_t instanceCount, RhiTlasBuildMode buildMode) const noexcept override;
	std::unique_ptr<GpuAllocationRecord> CreateScratchBuffer(std::uint64_t sizeInBytes, std::wstring_view debugName) override;
	std::unique_ptr<GpuAllocationRecord> CreateAccelerationStructure(std::uint64_t sizeInBytes, RhiRayTracingAccelerationStructureType type, std::wstring_view debugName) override;

	VulkanDevice& m_device;
	VulkanGpuMemoryAllocator& m_memoryAllocator;
};
