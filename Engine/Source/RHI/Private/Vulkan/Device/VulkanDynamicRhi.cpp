// Creates the Vulkan services, binding layouts and pipelines of one device.

#include "Vulkan/Device/VulkanDynamicRhi.h"

#include "Vulkan/Commands/VulkanCommandQueue.h"
#include "Vulkan/Descriptors/VulkanDescriptorService.h"
#include "Vulkan/Device/VulkanCapabilities.h"
#include "Vulkan/Device/VulkanDevice.h"
#include "Vulkan/Memory/VulkanGpuMemoryAllocator.h"
#include "Vulkan/Pipeline/VulkanBindingLayout.h"
#include "Vulkan/Pipeline/VulkanPipeline.h"
#include "Vulkan/Pipeline/VulkanRayTracingPipeline.h"
#include "Vulkan/RayTracing/VulkanRayTracingService.h"
#include "Vulkan/Resources/VulkanResourceService.h"
#include "Vulkan/Resources/VulkanUploadService.h"
#include "Vulkan/UI/VulkanImGuiRendererBackend.h"
#include "Presentation/SwapChain.h"
#include "RHI/Public/Presentation/RhiPresentationService.h"
#include "RHI/Public/Readback/RhiReadbackService.h"

VulkanDynamicRhi::VulkanDynamicRhi(VulkanDevice& device, VulkanGpuMemoryAllocator& memoryAllocator, SwapChain& swapChain, RhiCommandListExecutor& commandListExecutor) noexcept :
	m_device(device)
{
	const auto maximumFramesInFlight = swapChain.GetMaximumFramesInFlight();
	m_capabilities = BuildVulkanCapabilities(device, maximumFramesInFlight);

	auto descriptorService = std::make_unique<VulkanDescriptorService>(device, memoryAllocator, m_capabilities);
	m_imguiRendererBackend = std::make_unique<VulkanImGuiRendererBackend>(device, swapChain, *descriptorService);
	m_descriptorService = std::move(descriptorService);
	m_resourceService = std::make_unique<VulkanResourceService>(memoryAllocator, m_capabilities);
	m_uploadService = std::make_unique<VulkanUploadService>(memoryAllocator);
	m_rayTracingService = std::make_unique<VulkanRayTracingService>(device, memoryAllocator, m_capabilities);
	m_presentationService = std::make_unique<RhiPresentationService>(swapChain, *m_descriptorService);
	m_readbackService = std::make_unique<RhiReadbackService>(commandListExecutor, memoryAllocator, m_capabilities);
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
