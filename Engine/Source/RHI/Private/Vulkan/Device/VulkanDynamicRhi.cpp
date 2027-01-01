// Creates what one Vulkan device allocates from, its binding layouts and its pipelines.

#include "Vulkan/Device/VulkanDynamicRhi.h"

#include "Vulkan/Commands/VulkanCommandQueue.h"
#include "Vulkan/Descriptors/VulkanDescriptorAllocator.h"
#include "Vulkan/Device/VulkanCapabilities.h"
#include "Vulkan/Device/VulkanDevice.h"
#include "Vulkan/Memory/VulkanGpuMemoryAllocator.h"
#include "Vulkan/Pipeline/VulkanBindingLayout.h"
#include "Vulkan/Pipeline/VulkanPipeline.h"
#include "Vulkan/Pipeline/VulkanRayTracingPipeline.h"
#include "Vulkan/RayTracing/VulkanAccelerationStructureAllocator.h"
#include "Vulkan/Resources/VulkanResourceAllocator.h"
#include "Vulkan/Resources/VulkanStagingUploader.h"
#include "Vulkan/UI/VulkanImGuiRendererBackend.h"
#include "Presentation/SwapChain.h"
#include "RHI/Public/Presentation/RhiBackBuffer.h"

VulkanDynamicRhi::VulkanDynamicRhi(VulkanDevice& device, VulkanGpuMemoryAllocator& memoryAllocator, SwapChain& swapChain) noexcept :
	DynamicRhi(memoryAllocator),
	m_device(device)
{
	const auto maximumFramesInFlight = swapChain.GetMaximumFramesInFlight();
	m_capabilities = BuildVulkanCapabilities(device, maximumFramesInFlight);

	auto descriptorAllocator = std::make_unique<VulkanDescriptorAllocator>(device, memoryAllocator, m_capabilities);
	m_imguiRendererBackend = std::make_unique<VulkanImGuiRendererBackend>(device, swapChain, *descriptorAllocator);
	m_descriptorAllocator = std::move(descriptorAllocator);
	m_resourceAllocator = std::make_unique<VulkanResourceAllocator>(memoryAllocator, m_capabilities);
	m_stagingUploader = std::make_unique<VulkanStagingUploader>(memoryAllocator);
	m_accelerationStructureAllocator = std::make_unique<VulkanAccelerationStructureAllocator>(device, memoryAllocator, m_capabilities);
	m_backBuffer = std::make_unique<RhiBackBuffer>(swapChain, *m_descriptorAllocator);
}

std::unique_ptr<RhiBindingLayout> VulkanDynamicRhi::CreateBindingLayout(const RhiBindingLayoutDesc& desc)
{
	auto bindingLayout = CompileVulkanBindingLayout(m_device, desc);
	return bindingLayout;
}

std::unique_ptr<RhiPipeline> VulkanDynamicRhi::CreateGraphicsPipeline(const RhiGraphicsPipelineDesc& desc)
{
	auto graphicsPipeline = std::make_unique<VulkanPipeline>(m_device, desc);
	return graphicsPipeline;
}

std::unique_ptr<RhiPipeline> VulkanDynamicRhi::CreateComputePipeline(const RhiComputePipelineDesc& desc)
{
	auto computePipeline = std::make_unique<VulkanPipeline>(m_device, desc);
	return computePipeline;
}

std::unique_ptr<RhiRayTracingPipeline> VulkanDynamicRhi::CreateRayTracingPipeline(const RhiRayTracingPipelineDesc& desc)
{
	auto rayTracingPipeline = std::make_unique<VulkanRayTracingPipeline>(m_device, desc);
	return rayTracingPipeline;
}
