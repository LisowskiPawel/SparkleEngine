// Translates recorded RHI commands into one Vulkan command buffer.

#include "Vulkan/Commands/VulkanCommandList.h"
#if SPARKLE_WITH_GPU_CRASH_DEBUGGING
  #include "Vulkan/Diagnostics/GpuCrash/VulkanGpuCrash.h"
#endif

#include "Vulkan/Device/VulkanDevice.h"
#include "Vulkan/Memory/VulkanGpuMemoryAllocator.h"
#include "Vulkan/Pipeline/VulkanPipeline.h"

VulkanCommandList::VulkanCommandList(
	RhiQueueType queueType,
	VulkanGpuMemoryAllocator& memoryAllocator,
	RecordingUploadAllocator& uploads,
	const VulkanDevice& device,
	const VulkanDescriptorService& descriptorService,
	VulkanRecordingDescriptorPool& descriptorPool,
	VkCommandBuffer commandBuffer) :
	RhiCommandList(queueType, memoryAllocator, uploads),
	m_device(device),
	m_memoryAllocator(memoryAllocator),
	m_descriptorService(descriptorService),
	m_recordingDescriptorPool(descriptorPool),
	m_commandBuffer(commandBuffer),
	m_debugEvents(device.GetDebugEventFunctions())
{
	m_graphicsBindings.DescriptorSets.reserve(8);
	m_computeBindings.DescriptorSets.reserve(8);
	m_rayTracingBindings.DescriptorSets.reserve(8);
}

VulkanCommandList::~VulkanCommandList() noexcept
{
	ResetTrackedResources();
}

RhiBackendApi VulkanCommandList::GetBackendApi() const noexcept
{
	return RhiBackendApi::Vulkan;
}

NativeGraphicsCommandListHandle VulkanCommandList::GetNativeHandle() const noexcept
{
	return NativeGraphicsCommandListHandle{m_commandBuffer};
}

bool VulkanCommandList::SupportsDiagnosticScopes() const noexcept
{
#if SPARKLE_WITH_GPU_CRASH_DEBUGGING
	if (VulkanGpuCrash::SupportsCheckpoints())
	{
		return true;
	}
#endif
	return m_debugEvents.SupportsScopes();
}

void VulkanCommandList::BeginDiagnosticScope(std::string_view label, RhiDiagnosticLabelColor color) noexcept
{
#if SPARKLE_WITH_GPU_CRASH_DEBUGGING
	VulkanGpuCrash::Checkpoint(m_commandBuffer, m_gpuCrashScopes.Begin(label));
#endif
	VulkanDebugEvents::BeginScope(m_commandBuffer, m_debugEvents, label, color);
}

void VulkanCommandList::EndDiagnosticScope() noexcept
{
#if SPARKLE_WITH_GPU_CRASH_DEBUGGING
	VulkanGpuCrash::Checkpoint(m_commandBuffer, m_gpuCrashScopes.End());
#endif
	VulkanDebugEvents::EndScope(m_commandBuffer, m_debugEvents);
}

void VulkanCommandList::InsertDiagnosticMarker(std::string_view label, RhiDiagnosticLabelColor color) noexcept
{
#if SPARKLE_WITH_GPU_CRASH_DEBUGGING
	VulkanGpuCrash::Checkpoint(m_commandBuffer, m_gpuCrashScopes.Insert(label));
#endif
	VulkanDebugEvents::InsertMarker(m_commandBuffer, m_debugEvents, label, color);
}

void VulkanCommandList::SetPipeline(const RhiPipeline& pipeline) noexcept
{
	const auto& vulkanPipeline = static_cast<const VulkanPipeline&>(pipeline);
	if (vulkanPipeline.GetBindPoint() == VK_PIPELINE_BIND_POINT_COMPUTE)
	{
		EndRasterPass();
		m_computeBindings.PipelineLayout = vulkanPipeline.GetPipelineLayout();
	}
	else
	{
		m_graphicsBindings.PipelineLayout = vulkanPipeline.GetPipelineLayout();
	}
	vkCmdBindPipeline(m_commandBuffer, vulkanPipeline.GetBindPoint(), vulkanPipeline.GetPipeline());
}
