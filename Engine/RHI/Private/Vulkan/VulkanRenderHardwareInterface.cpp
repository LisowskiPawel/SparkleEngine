#include "Vulkan/VulkanRenderHardwareInterface.h"

#include "Vulkan/Capture/VulkanTextureReadback.h"
#include "Diagnostics/RhiDiagnostics.h"
#include "Vulkan/Descriptors/VulkanDescriptorService.h"
#include "Vulkan/Device/VulkanRhi.h"
#include "Vulkan/Device/VulkanCapabilities.h"
#include "Vulkan/Diagnostics/VulkanRenderDiagnostics.h"
#include "Interop/RhiInteropService.h"
#include "Vulkan/Memory/VulkanGpuMemoryAllocator.h"
#include "Vulkan/Pipeline/VulkanBindingLayout.h"
#include "Vulkan/Pipeline/VulkanPipeline.h"
#include "Vulkan/Pipeline/VulkanRayTracingPipeline.h"
#include "Vulkan/SwapChain/VulkanBackBufferPresentation.h"
#include "Pipeline/RhiPipelineServiceAdapter.h"
#include "Vulkan/RayTracing/VulkanRayTracingServices.h"
#include "Vulkan/Resources/VulkanResourceService.h"
#include "Vulkan/Resources/VulkanUploadService.h"
#include "Vulkan/Samplers/VulkanSamplerLibrary.h"
#include "Vulkan/SwapChain/VulkanSwapChain.h"
#include "Vulkan/UI/VulkanImGuiBackend.h"

#include <utility>

VulkanRenderHardwareInterface::VulkanRenderHardwareInterface(VulkanRhi& rhi, VulkanSwapChain& swapChain, VulkanGpuMemoryAllocator& memoryAllocator) noexcept :
	m_rhi(&rhi)
{
	m_captureService = std::make_unique<VulkanTextureReadback>(rhi, memoryAllocator);
	m_pipelineService = std::make_unique<RhiPipelineServiceAdapter<VulkanRhi, VulkanPipeline, VulkanRayTracingPipeline, CompileVulkanBindingLayout>>(rhi);
	m_rayTracingServices = std::make_unique<VulkanRayTracingServices>(rhi, memoryAllocator);
	auto descriptors = std::make_unique<VulkanDescriptorService>(rhi, memoryAllocator, m_capabilities);
	const NativeGraphicsDeviceHandle device{rhi.GetDevice()};
	const NativeGraphicsQueueHandle graphicsQueue{rhi.GetGraphicsQueue()};
	m_interopService = std::make_unique<RhiInteropService>(ERhiBackendApi::Vulkan, device, graphicsQueue, *descriptors);
	m_resourceService = std::make_unique<VulkanResourceService>(rhi, memoryAllocator, m_capabilities);
	m_presentationService = std::make_unique<VulkanBackBufferPresentation>(swapChain, *descriptors);
	m_uploadService = std::make_unique<VulkanUploadService>(memoryAllocator);
	m_samplerLibrary = std::make_unique<VulkanSamplerLibrary>(rhi, *descriptors);
	descriptors->SetSamplerLibrary(*m_samplerLibrary);
	m_imguiBackend = std::make_unique<VulkanImGuiBackend>(rhi, swapChain, *descriptors);
	m_diagnostics = CreateVulkanRenderDiagnostics(rhi, memoryAllocator);
	m_descriptorService = std::move(descriptors);
	RebuildSwapChainBackBufferViews();
	m_capabilities = BuildVulkanCapabilities(rhi, swapChain, false);
}

VulkanRenderHardwareInterface::~VulkanRenderHardwareInterface() noexcept = default;

VulkanDescriptorService& VulkanRenderHardwareInterface::GetVulkanDescriptors() noexcept
{
	return static_cast<VulkanDescriptorService&>(GetDescriptorService());
}

VulkanBackBufferPresentation& VulkanRenderHardwareInterface::GetVulkanPresentation() noexcept
{
	return static_cast<VulkanBackBufferPresentation&>(GetPresentationService());
}

std::uint32_t VulkanRenderHardwareInterface::GetCurrentFrameIndex() const noexcept
{
	return m_currentFrameIndex;
}

void VulkanRenderHardwareInterface::WaitForIdle() noexcept
{
	m_rhi->WaitForIdle();
	static_cast<VulkanResourceService&>(GetResourceService()).FlushDeferredResourceReleases();
}

void VulkanRenderHardwareInterface::SetCurrentFrameIndex(std::uint32_t frameIndex) noexcept
{
	m_currentFrameIndex = frameIndex;
}

void VulkanRenderHardwareInterface::ResetTransientFrameResources() noexcept
{
	GetVulkanDescriptors().BeginFrame(m_currentFrameIndex);
}

void VulkanRenderHardwareInterface::RebuildSwapChainBackBufferViews() noexcept
{
	GetVulkanPresentation().RebuildSwapChainBackBufferViews();
}
