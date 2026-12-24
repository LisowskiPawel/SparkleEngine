#include "Vulkan/VulkanPCH.h"

#include "Vulkan/Commands/VulkanRenderCommandList.h"

#include "Vulkan/VulkanTypeConversions.h"

#include "Vulkan/Descriptors/VulkanDescriptorService.h"
#include "Vulkan/Descriptors/VulkanRecordingDescriptorPool.h"
#include "Vulkan/Device/VulkanRhi.h"
#include "Vulkan/Memory/VulkanGpuMemoryAllocator.h"
#include "Vulkan/Pipeline/VulkanBindingLayout.h"
#include "Vulkan/Resources/VulkanRecordingUploadPage.h"
#include "Core/Public/Diagnostics/Verify.h"

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_vulkanRenderCommandListLogger, "RHI.Vulkan.CommandList");

VulkanRenderCommandList::ShaderBindingState& VulkanRenderCommandList::GetShaderBindingState(ERhiBindPoint bindPoint) noexcept
{
	switch (bindPoint)
	{
		case ERhiBindPoint::Graphics:
			return m_graphicsBindings;
		case ERhiBindPoint::Compute:
			return m_computeBindings;
		case ERhiBindPoint::RayTracing:
			return m_rayTracingBindings;
	}
	Diagnostics::Fatal(g_vulkanRenderCommandListLogger, __FILE__, __LINE__, "Unknown shader bind point.");
}

void VulkanRenderCommandList::SetBindingLayout(ERhiBindPoint bindPoint, const RenderBindingLayout& bindingLayout) noexcept
{
	auto& state = GetShaderBindingState(bindPoint);
	state.Layout = &static_cast<const VulkanBindingLayout&>(bindingLayout);
	const auto& layouts = state.Layout->GetDescriptorSetLayouts();
	// Each pass supplies a complete binding set. Draws and dispatches may reuse it after it is bound.
	state.DescriptorSets.resize(layouts.size());
	for (std::uint32_t index = 0; index < layouts.size(); ++index)
	{
		const auto requirements = state.Layout->GetDescriptorSetRequirements(index);
		state.DescriptorSets[index] = m_recordingDescriptorPool->AllocateSet(layouts[index], requirements);
	}
	state.bPending = true;
}

void VulkanRenderCommandList::ResetBoundState() noexcept
{
	EndDynamicRenderingIfNeeded();
	ResetShaderBindingState(m_graphicsBindings);
	ResetShaderBindingState(m_computeBindings);
	ResetShaderBindingState(m_rayTracingBindings);
	m_boundRayTracingPipeline = nullptr;
}

bool VulkanRenderCommandList::BindConstantBuffer(ERhiBindPoint bindPoint, std::uint32_t bindingIndex, const void* data, std::uint32_t sizeInBytes) noexcept
{
	const bool bCanUpload = m_bIsRecording && m_recordingUploadPage != nullptr;
	if (!bCanUpload || !m_descriptorAllocator)
	{
		return false;
	}

	auto& state = GetShaderBindingState(bindPoint);
	const auto* binding = FindBindingByIndex(state.Layout, bindingIndex);
	if (!binding || binding->Type != CompiledBindingType::ConstantBuffer)
	{
		return false;
	}

	const auto buffer = m_recordingUploadPage->AllocateAndCopy(data, sizeInBytes);
	if (buffer.buffer == VK_NULL_HANDLE)
	{
		return false;
	}

	const auto descriptorSet = GetWritableDescriptorSet(state, binding->BindingPoint.Set);
	if (descriptorSet == VK_NULL_HANDLE)
	{
		return false;
	}
	m_descriptorAllocator->WriteBufferDescriptor(descriptorSet, *binding, buffer.buffer, buffer.offset, buffer.range);
	return true;
}

void VulkanRenderCommandList::BindAccelerationStructure(ERhiBindPoint bindPoint, std::uint32_t bindingIndex, RhiResourceHandle resource) noexcept
{
	auto& state = GetShaderBindingState(bindPoint);
	const auto* binding = FindBindingByIndex(state.Layout, bindingIndex);
	if (!binding || !m_descriptorAllocator)
	{
		return;
	}
	const auto descriptorSet = GetWritableDescriptorSet(state, binding->BindingPoint.Set);
	if (descriptorSet == VK_NULL_HANDLE)
	{
		Diagnostics::Fatal(g_vulkanRenderCommandListLogger, __FILE__, __LINE__, "Vulkan command binding could not prepare its descriptor set.");
	}
	WriteAccelerationStructureBinding(descriptorSet, *binding, resource);
}

void VulkanRenderCommandList::BindDescriptorTable(ERhiBindPoint bindPoint, std::uint32_t bindingIndex, RhiDescriptorTableHandle tableBinding) noexcept
{
	auto& state = GetShaderBindingState(bindPoint);
	const auto* binding = FindBindingByIndex(state.Layout, bindingIndex);
	if (!binding || !m_descriptorAllocator)
	{
		return;
	}
	const auto descriptorSet = GetWritableDescriptorSet(state, binding->BindingPoint.Set);
	if (descriptorSet == VK_NULL_HANDLE)
	{
		Diagnostics::Fatal(g_vulkanRenderCommandListLogger, __FILE__, __LINE__, "Vulkan command binding could not prepare its descriptor set.");
	}
	if (binding->Type != CompiledBindingType::ImmutableSampler)
	{
		m_descriptorAllocator->WriteDescriptorTable(descriptorSet, *binding, tableBinding);
	}
}

void VulkanRenderCommandList::BindDescriptorTable(ERhiBindPoint bindPoint, std::uint32_t bindingIndex, RhiGpuDescriptorHandle baseDescriptor) noexcept
{
	auto& state = GetShaderBindingState(bindPoint);
	const auto* binding = FindBindingByIndex(state.Layout, bindingIndex);
	if (!binding || !m_descriptorAllocator)
	{
		return;
	}
	const auto descriptorSet = GetWritableDescriptorSet(state, binding->BindingPoint.Set);
	if (descriptorSet == VK_NULL_HANDLE)
	{
		Diagnostics::Fatal(g_vulkanRenderCommandListLogger, __FILE__, __LINE__, "Vulkan command binding could not prepare its descriptor set.");
	}
	const auto entry = m_descriptorService->ResolveRecordingDescriptor(baseDescriptor);
	VulkanDescriptorWrites::Write(*m_rhi, descriptorSet, *binding, std::span(&entry, 1));
}

void VulkanRenderCommandList::SetPushConstants(ERhiBindPoint bindPoint, std::uint32_t bindingIndex, std::uint32_t num32BitValues, const void* data, std::uint32_t destOffsetIn32BitValues) noexcept
{
	const auto& state = GetShaderBindingState(bindPoint);
	const CompiledBinding* const binding = FindBindingByIndex(state.Layout, bindingIndex);
	if (state.PipelineLayout == VK_NULL_HANDLE || binding == nullptr || data == nullptr || num32BitValues == 0)
	{
		return;
	}

	const VkShaderStageFlags stageFlags = VulkanTypeConversions::ToVkShaderStages(binding->VisibilityMask);
	vkCmdPushConstants(m_commandBuffer, state.PipelineLayout, stageFlags, destOffsetIn32BitValues * sizeof(std::uint32_t), num32BitValues * sizeof(std::uint32_t), data);
}

const CompiledBinding* VulkanRenderCommandList::FindBindingByIndex(const VulkanBindingLayout* layout, std::uint32_t bindingIndex) noexcept
{
	const auto bindings = layout ? layout->GetBindings() : std::span<const CompiledBinding>{};
	return bindingIndex < bindings.size() ? &bindings[bindingIndex] : nullptr;
}

void VulkanRenderCommandList::WriteAccelerationStructureBinding(VkDescriptorSet descriptorSet, const CompiledBinding& binding, RhiResourceHandle resourceHandle) noexcept
{
	VulkanRecordingResource resource;
	const bool bResolved = ResolveResource(resourceHandle, resource);
	if (!bResolved || resource.AccelerationStructure == VK_NULL_HANDLE)
	{
		Diagnostics::Fatal(g_vulkanRenderCommandListLogger, __FILE__, __LINE__, "Vulkan acceleration-structure binding references an unresolved resource.");
	}

	m_descriptorAllocator->WriteAccelerationStructureDescriptor(descriptorSet, binding, resource.AccelerationStructure);
}

VkDescriptorSet VulkanRenderCommandList::GetWritableDescriptorSet(const ShaderBindingState& state, std::uint32_t setIndex) noexcept
{
	const bool bWritable = state.bPending && setIndex < state.DescriptorSets.size();
	return bWritable ? state.DescriptorSets[setIndex] : VK_NULL_HANDLE;
}

void VulkanRenderCommandList::ResetShaderBindingState(ShaderBindingState& state) noexcept
{
	state.Layout = nullptr;
	state.PipelineLayout = VK_NULL_HANDLE;
	state.DescriptorSets.clear();
	state.bPending = false;
}

void VulkanRenderCommandList::FlushShaderDescriptorSets(VkPipelineBindPoint bindPoint, ShaderBindingState& state) noexcept
{
	if (!state.bPending)
	{
		return;
	}
	if (!state.DescriptorSets.empty())
	{
		const auto count = static_cast<std::uint32_t>(state.DescriptorSets.size());
		vkCmdBindDescriptorSets(m_commandBuffer, bindPoint, state.PipelineLayout, 0, count, state.DescriptorSets.data(), 0, nullptr);
	}
	state.bPending = false;
}

void VulkanRenderCommandList::FlushGraphicsDescriptorSets() noexcept
{
	FlushShaderDescriptorSets(VK_PIPELINE_BIND_POINT_GRAPHICS, m_graphicsBindings);
}

void VulkanRenderCommandList::FlushComputeDescriptorSets() noexcept
{
	FlushShaderDescriptorSets(VK_PIPELINE_BIND_POINT_COMPUTE, m_computeBindings);
}

void VulkanRenderCommandList::FlushRayTracingDescriptorSets() noexcept
{
	FlushShaderDescriptorSets(VK_PIPELINE_BIND_POINT_RAY_TRACING_KHR, m_rayTracingBindings);
}
