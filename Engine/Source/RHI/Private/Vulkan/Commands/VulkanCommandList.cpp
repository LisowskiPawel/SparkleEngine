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
	const VulkanDescriptorAllocator& descriptorAllocator,
	VulkanRecordingDescriptorPool& descriptorPool,
	VkCommandBuffer commandBuffer) :
	RhiCommandList(queueType, memoryAllocator, uploads),
	m_device(device),
	m_memoryAllocator(memoryAllocator),
	m_descriptorAllocator(descriptorAllocator),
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
	auto nativeHandle = NativeGraphicsCommandListHandle{m_commandBuffer};
	return nativeHandle;
}

bool VulkanCommandList::SupportsDiagnosticScopes() const noexcept
{
#if SPARKLE_WITH_GPU_CRASH_DEBUGGING
	const bool bSupportsCheckpoints = VulkanGpuCrash::SupportsCheckpoints();
	if (bSupportsCheckpoints)
	{
		return true;
	}
#endif

	const bool bDiagnosticScopes = m_debugEvents.SupportsScopes();
	return bDiagnosticScopes;
}

void VulkanCommandList::BeginDiagnosticScope(std::string_view label, RhiDiagnosticLabelColor color) noexcept
{
#if SPARKLE_WITH_GPU_CRASH_DEBUGGING
	const auto checkpoint = m_gpuCrashScopes.Begin(label);
	VulkanGpuCrash::Checkpoint(m_commandBuffer, checkpoint);
#endif

	VulkanDebugEvents::BeginScope(m_commandBuffer, m_debugEvents, label, color);
}

void VulkanCommandList::EndDiagnosticScope() noexcept
{
#if SPARKLE_WITH_GPU_CRASH_DEBUGGING
	const auto checkpoint = m_gpuCrashScopes.End();
	VulkanGpuCrash::Checkpoint(m_commandBuffer, checkpoint);
#endif

	VulkanDebugEvents::EndScope(m_commandBuffer, m_debugEvents);
}

void VulkanCommandList::InsertDiagnosticMarker(std::string_view label, RhiDiagnosticLabelColor color) noexcept
{
#if SPARKLE_WITH_GPU_CRASH_DEBUGGING
	const auto checkpoint = m_gpuCrashScopes.Insert(label);
	VulkanGpuCrash::Checkpoint(m_commandBuffer, checkpoint);
#endif

	VulkanDebugEvents::InsertMarker(m_commandBuffer, m_debugEvents, label, color);
}

void VulkanCommandList::SetPipeline(const RhiPipeline& pipeline) noexcept
{
	const auto& vulkanPipeline = static_cast<const VulkanPipeline&>(pipeline);
	const bool bGetBindPointMatches = vulkanPipeline.GetBindPoint() == VK_PIPELINE_BIND_POINT_COMPUTE;
	if (bGetBindPointMatches)
	{
		EndRasterPass();
		m_computeBindings.PipelineLayout = vulkanPipeline.GetPipelineLayout();
	}
	else
	{
		m_graphicsBindings.PipelineLayout = vulkanPipeline.GetPipelineLayout();
	}

	const auto bindPoint = vulkanPipeline.GetBindPoint();
	const auto pipelineHandle = vulkanPipeline.GetPipeline();
	vkCmdBindPipeline(m_commandBuffer, bindPoint, pipelineHandle);
}
