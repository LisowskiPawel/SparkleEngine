#pragma once

#include "RayTracing/RhiRayTracingPipelineDesc.h"
#include "Vulkan/Memory/VulkanGpuAllocation.h"

#include <memory>

class VulkanGpuMemoryAllocator;
class VulkanRhi;

class VulkanRayTracingShaderTable final : public RayTracingShaderTable
{
public:
	VulkanRayTracingShaderTable(VulkanRhi& rhi, VulkanGpuMemoryAllocator& memoryAllocator, const RayTracingShaderTableDesc& desc);
	~VulkanRayTracingShaderTable() noexcept override;

	RhiResourceHandle GetResource() const noexcept override { return m_allocation != nullptr ? GetVulkanResourceHandle(*m_allocation) : RhiResourceHandle{}; }

	VkDeviceAddress GetDeviceAddress() const noexcept { return m_allocation != nullptr ? m_allocation->Native.BufferDeviceAddress : 0; }

private:
	VulkanGpuMemoryAllocator* m_memoryAllocator = nullptr;
	std::unique_ptr<VulkanGpuAllocationRecord> m_allocation;
};
