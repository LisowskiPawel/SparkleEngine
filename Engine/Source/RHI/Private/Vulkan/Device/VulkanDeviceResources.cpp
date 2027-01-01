// Assembles the Vulkan device, memory, swap chain and command contexts that carry out the frame of one window.

#include "Device/RhiBackendFactories.h"
#include "RHI/Public/Device/RhiDeviceDesc.h"
#include "RHI/Public/Device/RhiDeviceResources.h"

#include "Vulkan/Commands/VulkanCommandQueue.h"
#include "Vulkan/Commands/VulkanCommandRecordingContext.h"
#include "Vulkan/Descriptors/VulkanDescriptorAllocator.h"
#include "Vulkan/Device/VulkanDevice.h"
#include "Vulkan/Device/VulkanDynamicRhi.h"
#include "Vulkan/Memory/VulkanGpuMemoryAllocator.h"
#include "Vulkan/Presentation/VulkanSwapChain.h"

class VulkanDeviceResources final : public RhiDeviceResources
{
public:
	VulkanDeviceResources(Window& window, const RhiDeviceDesc& desc) noexcept;
	~VulkanDeviceResources() noexcept override;

	DynamicRhi& GetDynamicRhi() noexcept override { return m_dynamicRhi; }

	const DynamicRhi& GetDynamicRhi() const noexcept override { return m_dynamicRhi; }

private:
	void* GetExternalCaptureRoot() noexcept override;

	const GraphicsDevice& GetDevice() const noexcept override { return m_device; }

	CommandRecordingContext& GetCommandRecordingContext() noexcept override { return m_commandRecordingContext; }

	GpuMemoryAllocator& GetMemoryAllocator() noexcept override { return m_memoryAllocator; }

	SwapChain& GetSwapChain() noexcept override { return m_swapChain; }

	VulkanDevice m_device;
	VulkanGpuMemoryAllocator m_memoryAllocator;
	VulkanSwapChain m_swapChain;
	VulkanDynamicRhi m_dynamicRhi;
	VulkanCommandRecordingContext m_commandRecordingContext;
};

std::unique_ptr<RhiDeviceResources> CreateVulkanDeviceResources(Window& window, const RhiDeviceDesc& desc) noexcept
{
	auto vulkanDeviceResources = std::make_unique<VulkanDeviceResources>(window, desc);
	return vulkanDeviceResources;
}

VulkanDeviceResources::VulkanDeviceResources(Window& window, const RhiDeviceDesc& desc) noexcept :
	RhiDeviceResources(desc),
	m_device(desc.InterposerHooks),
	m_memoryAllocator(m_device),
	m_swapChain(m_device, window, m_memoryAllocator),
	m_dynamicRhi(m_device, m_memoryAllocator, m_swapChain),
	m_commandRecordingContext(m_device, m_memoryAllocator, static_cast<VulkanDescriptorAllocator&>(m_dynamicRhi.GetDescriptorAllocator()), m_swapChain.GetMaximumFramesInFlight())
{
}

VulkanDeviceResources::~VulkanDeviceResources() noexcept
{
	AssertOwner();
	DiscardCurrentGraphicsRecording();

	// Streamline shutdown requires the native swap chain and device to remain alive.
	m_device.ShutdownInterposer();
}

void* VulkanDeviceResources::GetExternalCaptureRoot() noexcept
{
	// Vulkan uses the dispatch-table root inside VkInstance, as specified by
	// RenderDoc's RENDERDOC_DEVICEPOINTER_FROM_VKINSTANCE, never VkDevice.
	const auto instance = m_device.GetInstance();
	auto externalCaptureRoot = *reinterpret_cast<void**>(instance);
	return externalCaptureRoot;
}
