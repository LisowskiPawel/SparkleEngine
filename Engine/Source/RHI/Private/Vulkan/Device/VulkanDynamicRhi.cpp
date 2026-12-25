#include "Vulkan/Device/VulkanDynamicRhi.h"

#include "Vulkan/Capture/VulkanCaptureService.h"
#include "Vulkan/Descriptors/VulkanDescriptorService.h"
#include "Vulkan/Device/VulkanDevice.h"
#include "Vulkan/Device/VulkanCapabilities.h"
#include "Vulkan/Memory/VulkanGpuMemoryAllocator.h"
#include "Vulkan/Pipeline/VulkanBindingLayout.h"
#include "Vulkan/Pipeline/VulkanPipeline.h"
#include "Vulkan/Pipeline/VulkanRayTracingPipeline.h"
#include "Vulkan/Presentation/VulkanPresentationService.h"
#include "Vulkan/RayTracing/VulkanRayTracingService.h"
#include "Vulkan/Resources/VulkanResourceService.h"
#include "Vulkan/Resources/VulkanUploadService.h"
#include "Vulkan/Presentation/VulkanSwapChain.h"
#include "Vulkan/UI/VulkanImGuiRenderer.h"

#include <utility>

VulkanDynamicRhi::VulkanDynamicRhi(VulkanDevice& device, VulkanSwapChain& swapChain, VulkanGpuMemoryAllocator& memoryAllocator) noexcept :
	m_device(device),
	m_memoryAllocator(memoryAllocator)
{
	m_captureService = std::make_unique<VulkanCaptureService>(device, memoryAllocator);
	m_rayTracingService = std::make_unique<VulkanRayTracingService>(device, memoryAllocator);
	auto descriptors = std::make_unique<VulkanDescriptorService>(device, memoryAllocator, m_capabilities);
	const NativeGraphicsDeviceHandle nativeDevice{device.GetNativeDevice()};
	const NativeGraphicsQueueHandle graphicsQueue{device.GetQueue(RhiQueueType::Graphics)};
	m_nativeDeviceQueue = {.BackendApi = RhiBackendApi::Vulkan, .Device = nativeDevice, .GraphicsQueue = graphicsQueue};
	m_resourceService = std::make_unique<VulkanResourceService>(device, memoryAllocator, m_capabilities);
	m_presentationService = std::make_unique<VulkanPresentationService>(swapChain, *descriptors);
	m_uploadService = std::make_unique<VulkanUploadService>(memoryAllocator);
	m_imguiRenderer = std::make_unique<VulkanImGuiRenderer>(device, swapChain, *descriptors);
	m_descriptorService = std::move(descriptors);
	RebuildSwapChainBackBufferViews();
	m_capabilities = BuildVulkanCapabilities(device, swapChain);
}

VulkanDynamicRhi::~VulkanDynamicRhi() noexcept = default;

VulkanDescriptorService& VulkanDynamicRhi::GetVulkanDescriptors() noexcept
{
	return static_cast<VulkanDescriptorService&>(GetDescriptorService());
}

VulkanPresentationService& VulkanDynamicRhi::GetVulkanPresentation() noexcept
{
	return static_cast<VulkanPresentationService&>(GetPresentationService());
}

std::uint32_t VulkanDynamicRhi::GetCurrentFrameIndex() const noexcept
{
	return m_currentFrameIndex;
}

std::unique_ptr<RhiBindingLayout> VulkanDynamicRhi::CreateBindingLayout(const RhiBindingLayoutDesc& desc)
{
	return CompileVulkanBindingLayout(m_device, desc);
}

std::unique_ptr<RhiPipeline> VulkanDynamicRhi::CreateGraphicsPipeline(const RhiGraphicsPipelineDesc& desc)
{
	return std::make_unique<VulkanPipeline>(m_device, desc);
}

std::unique_ptr<RhiPipeline> VulkanDynamicRhi::CreateComputePipeline(const RhiComputePipelineDesc& desc)
{
	return std::make_unique<VulkanPipeline>(m_device, desc);
}

std::unique_ptr<RhiRayTracingPipeline> VulkanDynamicRhi::CreateRayTracingPipeline(const RhiRayTracingPipelineDesc& desc)
{
	return std::make_unique<VulkanRayTracingPipeline>(m_device, desc);
}

void VulkanDynamicRhi::WaitForIdle() noexcept
{
	m_device.WaitForIdle();
	m_memoryAllocator.FlushPendingReleases();
}

void VulkanDynamicRhi::SetCurrentFrameIndex(std::uint32_t frameIndex) noexcept
{
	m_currentFrameIndex = frameIndex;
}

void VulkanDynamicRhi::RebuildSwapChainBackBufferViews() noexcept
{
	GetVulkanPresentation().RebuildSwapChainBackBufferViews();
}
