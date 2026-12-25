#include "Vulkan/Commands/VulkanRhiCommandList.h"
#if SPARKLE_WITH_GPU_CRASH_DEBUGGING
#include "Vulkan/Diagnostics/GpuCrash/VulkanGpuCrash.h"
#endif

#include "Vulkan/Device/VulkanRhi.h"
#include "Vulkan/Memory/VulkanGpuMemoryAllocator.h"
#include "Vulkan/Pipeline/VulkanPipeline.h"
#include "RHI/Public/Interop/RhiInteropService.h"

VulkanRhiCommandList::VulkanRhiCommandList(
	const VulkanRhi& rhi,
	const VulkanGpuMemoryAllocator& memoryAllocator,
	const VulkanDescriptorService& descriptorService,
	VulkanDescriptorAllocator& descriptorAllocator,
	VulkanRecordingDescriptorPool& descriptorPool,
	VulkanRecordingUploadPage& uploadPage,
	VkCommandBuffer commandBuffer,
	ERhiQueueType queueType) :
	RhiCommandList(queueType),
	m_rhi(rhi),
	m_memoryAllocator(memoryAllocator),
	m_descriptorService(descriptorService),
	m_descriptorAllocator(descriptorAllocator),
	m_recordingDescriptorPool(descriptorPool),
	m_recordingUploadPage(uploadPage),
	m_commandBuffer(commandBuffer),
	m_debugEvents(rhi.GetDebugEventFunctions())
{
	m_graphicsBindings.DescriptorSets.reserve(8);
	m_computeBindings.DescriptorSets.reserve(8);
	m_rayTracingBindings.DescriptorSets.reserve(8);
}

VulkanRhiCommandList::~VulkanRhiCommandList() noexcept
{
	ResetTrackedResources();
}

ERhiBackendApi VulkanRhiCommandList::GetBackendApi() const noexcept
{
	return ERhiBackendApi::Vulkan;
}

RhiRecordingResourceLifetime* VulkanRhiCommandList::RetainResource(RhiResourceHandle resource) noexcept
{
	return m_memoryAllocator.RetainRecordingResource(resource, IsCoordinatorRecording());
}

NativeGraphicsCommandListHandle VulkanRhiCommandList::GetNativeHandle(const RhiNativeInteropRequest& request) const noexcept
{
	return IsRhiNativeInteropRequestValid(request) ? NativeGraphicsCommandListHandle{m_commandBuffer} : NativeGraphicsCommandListHandle{};
}

bool VulkanRhiCommandList::SupportsDiagnosticScopes() const noexcept
{
	#if SPARKLE_WITH_GPU_CRASH_DEBUGGING
	if (VulkanGpuCrash::SupportsCheckpoints())
	{
		return true;
	}
	#endif
	return m_debugEvents.SupportsScopes();
}

void VulkanRhiCommandList::BeginDiagnosticScope(std::string_view label, RhiDiagnosticLabelColor color) noexcept
{
	#if SPARKLE_WITH_GPU_CRASH_DEBUGGING
	VulkanGpuCrash::Checkpoint(m_commandBuffer, m_gpuCrashScopes.Begin(label));
	#endif
	VulkanDebugEvents::BeginScope(m_commandBuffer, m_debugEvents, label, color);
}

void VulkanRhiCommandList::EndDiagnosticScope() noexcept
{
	#if SPARKLE_WITH_GPU_CRASH_DEBUGGING
	VulkanGpuCrash::Checkpoint(m_commandBuffer, m_gpuCrashScopes.End());
	#endif
	VulkanDebugEvents::EndScope(m_commandBuffer, m_debugEvents);
}

void VulkanRhiCommandList::InsertDiagnosticMarker(std::string_view label, RhiDiagnosticLabelColor color) noexcept
{
	#if SPARKLE_WITH_GPU_CRASH_DEBUGGING
	VulkanGpuCrash::Checkpoint(m_commandBuffer, m_gpuCrashScopes.Insert(label));
	#endif
	VulkanDebugEvents::InsertMarker(m_commandBuffer, m_debugEvents, label, color);
}

void VulkanRhiCommandList::SetPipeline(const RhiPipeline& pipeline) noexcept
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
