#pragma once

#include "RHI/Public/RayTracing/RhiRayTracingPipelineDesc.h"
#include "Vulkan/Memory/VulkanGpuAllocation.h"

#include <memory>

class VulkanGpuMemoryAllocator;
class VulkanDevice;

class VulkanRayTracingShaderTable final : public RhiRayTracingShaderTable
{
public:
	VulkanRayTracingShaderTable(VulkanDevice& device, VulkanGpuMemoryAllocator& memoryAllocator, const RhiRayTracingShaderTableDesc& desc);
	~VulkanRayTracingShaderTable() noexcept override;

	RhiResourceHandle GetResource() const noexcept override { return GetVulkanResourceHandle(*m_allocation); }

	VkDeviceAddress GetDeviceAddress() const noexcept { return m_allocation->Native.BufferDeviceAddress; }

private:
	VulkanGpuMemoryAllocator* m_memoryAllocator = nullptr;
	std::unique_ptr<VulkanGpuAllocationRecord> m_allocation;
};
