#include "Vulkan/Commands/VulkanRenderCommandList.h"
#if SPARKLE_WITH_GPU_CRASH_DEBUGGING
#include "Vulkan/Diagnostics/GpuCrash/VulkanGpuCrash.h"
#endif

#include "Vulkan/Memory/VulkanGpuMemoryAllocator.h"
#include "Vulkan/Pipeline/VulkanPipeline.h"
#include "Vulkan/Resources/VulkanRecordingUploadPage.h"
#include "Interop/RhiInteropService.h"

#include <cassert>

VulkanRenderCommandList::VulkanRenderCommandList()
{
	ReserveShaderBindingState(m_graphicsBindings, 8);
	ReserveShaderBindingState(m_computeBindings, 8);
	ReserveShaderBindingState(m_rayTracingBindings, 8);

	m_retainedDescriptorTables.reserve(32);
	m_retainedDescriptorHandles.reserve(32);
	m_retainedDescriptorBuffers.reserve(32);
}

VulkanRenderCommandList::~VulkanRenderCommandList() noexcept
{
	ResetTrackedResources();
}

void VulkanRenderCommandList::CloseOpenRendering() noexcept
{
	EndDynamicRenderingIfNeeded();
}

RhiGpuVirtualAddress VulkanRenderCommandList::AllocateUniformConstantBuffer(const void* data, std::uint32_t sizeInBytes) noexcept
{
	return m_bIsRecording && m_recordingUploadPage != nullptr ? m_recordingUploadPage->AllocateAndCopy(data, sizeInBytes) : RhiGpuVirtualAddress{};
}

void VulkanRenderCommandList::SetNativeCommandBuffer(VkCommandBuffer commandBuffer, const VulkanDebugEventFunctions& debugEvents) noexcept
{
	assert(commandBuffer != VK_NULL_HANDLE);
	assert(m_rhi != nullptr && m_memoryAllocator != nullptr);
	m_commandBuffer = commandBuffer;
	#if SPARKLE_WITH_GPU_CRASH_DEBUGGING
	m_gpuCrashScopes.Reset();
	#endif
	m_bDynamicRenderingActive = false;
	m_renderTargets = {};
	m_renderTargetCount = 0;
	m_depthStencil = VK_NULL_HANDLE;
	m_depthStencilAspectMask = 0;
	m_bHasScissorRect = false;
	ClearShaderBindingDescriptors(m_graphicsBindings);
	ClearShaderBindingDescriptors(m_computeBindings);
	ClearShaderBindingDescriptors(m_rayTracingBindings);
	m_retainedDescriptorTables.clear();
	m_retainedDescriptorHandles.clear();
	m_retainedDescriptorBuffers.clear();
	m_debugEvents = debugEvents;
}

ERhiBackendApi VulkanRenderCommandList::GetBackendApi() const noexcept
{
	return ERhiBackendApi::Vulkan;
}

bool VulkanRenderCommandList::IsCoordinatorRecording() const noexcept
{
	return m_recordingOwner.IsCoordinator();
}

RhiRecordingResourceLifetime* VulkanRenderCommandList::RetainResource(RhiResourceHandle resource) noexcept
{
	if (m_memoryAllocator == nullptr)
	{
		return nullptr;
	}

	auto* lifetime = m_memoryAllocator->RetainRecordingResource(resource);
	if (lifetime == nullptr && IsCoordinatorRecording())
	{
		lifetime = m_memoryAllocator->RetainCoordinatorRecordingResource(resource);
	}
	return lifetime;
}

NativeGraphicsCommandListHandle VulkanRenderCommandList::GetNativeHandle(const RhiNativeInteropRequest& request) const noexcept
{
	return IsRhiNativeInteropRequestValid(request) ? NativeGraphicsCommandListHandle{m_commandBuffer} : NativeGraphicsCommandListHandle{};
}

bool VulkanRenderCommandList::SupportsDiagnosticScopes() const noexcept
{
	#if SPARKLE_WITH_GPU_CRASH_DEBUGGING
	if (VulkanGpuCrash::SupportsCheckpoints())
	{
		return true;
	}
	#endif
	return m_commandBuffer != VK_NULL_HANDLE && m_debugEvents.SupportsScopes();
}

void VulkanRenderCommandList::BeginDiagnosticScope(std::string_view label, RhiDiagnosticLabelColor color) noexcept
{
	#if SPARKLE_WITH_GPU_CRASH_DEBUGGING
	VulkanGpuCrash::Checkpoint(m_commandBuffer, m_gpuCrashScopes.Begin(label));
	#endif
	VulkanDebugEvents::BeginScope(m_commandBuffer, m_debugEvents, label, color);
}

void VulkanRenderCommandList::EndDiagnosticScope() noexcept
{
	#if SPARKLE_WITH_GPU_CRASH_DEBUGGING
	VulkanGpuCrash::Checkpoint(m_commandBuffer, m_gpuCrashScopes.End());
	#endif
	VulkanDebugEvents::EndScope(m_commandBuffer, m_debugEvents);
}

void VulkanRenderCommandList::InsertDiagnosticMarker(std::string_view label, RhiDiagnosticLabelColor color) noexcept
{
	#if SPARKLE_WITH_GPU_CRASH_DEBUGGING
	VulkanGpuCrash::Checkpoint(m_commandBuffer, m_gpuCrashScopes.Insert(label));
	#endif
	VulkanDebugEvents::InsertMarker(m_commandBuffer, m_debugEvents, label, color);
}

void VulkanRenderCommandList::SetPipeline(const RenderPipeline& pipeline) noexcept
{
	const auto& vulkanPipeline = static_cast<const VulkanPipeline&>(pipeline);
	if (vulkanPipeline.GetBindPoint() == VK_PIPELINE_BIND_POINT_COMPUTE)
	{
		EndDynamicRenderingIfNeeded();
		m_computeBindings.PipelineLayout = vulkanPipeline.GetPipelineLayout();
	}
	else
	{
		m_graphicsBindings.PipelineLayout = vulkanPipeline.GetPipelineLayout();
	}
	vkCmdBindPipeline(m_commandBuffer, vulkanPipeline.GetBindPoint(), vulkanPipeline.GetPipeline());
}
