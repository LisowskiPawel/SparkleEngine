#include "Vulkan/VulkanPCH.h"

#include "Vulkan/Commands/VulkanRenderCommandList.h"

#include "Vulkan/VulkanTypeConversions.h"

#include "Vulkan/Descriptors/VulkanDescriptorAllocator.h"
#include "Vulkan/Descriptors/VulkanRecordingDescriptorPool.h"
#include "Vulkan/Device/VulkanRhi.h"
#include "Vulkan/Memory/VulkanGpuMemoryAllocator.h"
#include "Vulkan/Pipeline/VulkanBindingLayout.h"
#include "Vulkan/Resources/VulkanRecordingUploadPage.h"
#include "Core/Public/Diagnostics/Verify.h"

#include <array>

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
	state.DescriptorSets.assign(state.Layout->GetDescriptorSetLayouts().size(), {});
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
	if (!m_bIsRecording || !m_recordingUploadPage || !m_descriptorAllocator)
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

	auto* descriptor = PrepareDescriptorSet(state, binding->BindingPoint.Set);
	if (!descriptor || descriptor->Handle == VK_NULL_HANDLE)
	{
		return false;
	}
	m_descriptorAllocator->WriteBufferDescriptor(descriptor->Handle, *binding, buffer.buffer, buffer.offset, buffer.range);
	descriptor->bDirty = true;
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
	auto* descriptor = PrepareDescriptorSet(state, binding->BindingPoint.Set);
	if (!descriptor)
	{
		Diagnostics::Fatal(g_vulkanRenderCommandListLogger, __FILE__, __LINE__, "Vulkan command binding could not prepare its descriptor set.");
	}
	WriteAccelerationStructureBinding(descriptor->Handle, *binding, resource);
	descriptor->bDirty = true;
}

void VulkanRenderCommandList::BindDescriptorTable(ERhiBindPoint bindPoint, std::uint32_t bindingIndex, RhiDescriptorTableBinding tableBinding) noexcept
{
	auto& state = GetShaderBindingState(bindPoint);
	const auto* binding = FindBindingByIndex(state.Layout, bindingIndex);
	if (!binding || !m_descriptorAllocator)
	{
		return;
	}
	auto* descriptor = PrepareDescriptorSet(state, binding->BindingPoint.Set);
	if (!descriptor)
	{
		Diagnostics::Fatal(g_vulkanRenderCommandListLogger, __FILE__, __LINE__, "Vulkan command binding could not prepare its descriptor set.");
	}
	if (binding->Type != CompiledBindingType::ImmutableSampler)
	{
		m_descriptorAllocator->WriteDescriptorTable(descriptor->Handle, *binding, tableBinding);
	}
	descriptor->bDirty = true;
}

void VulkanRenderCommandList::BindDescriptorTable(ERhiBindPoint bindPoint, std::uint32_t bindingIndex, RhiGpuDescriptorHandle baseDescriptor) noexcept
{
	auto& state = GetShaderBindingState(bindPoint);
	const auto* binding = FindBindingByIndex(state.Layout, bindingIndex);
	if (!binding || !m_descriptorAllocator)
	{
		return;
	}
	auto* descriptor = PrepareDescriptorSet(state, binding->BindingPoint.Set);
	if (!descriptor)
	{
		Diagnostics::Fatal(g_vulkanRenderCommandListLogger, __FILE__, __LINE__, "Vulkan command binding could not prepare its descriptor set.");
	}
	m_descriptorAllocator->WriteDescriptorHandle(descriptor->Handle, *binding, baseDescriptor);
	descriptor->bDirty = true;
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
	if (layout == nullptr)
	{
		return nullptr;
	}

	const CompiledBinding* const bindings = layout->GetBindings();
	for (std::size_t index = 0; index < layout->GetBindingCount(); ++index)
	{
		if (bindings[index].BindingIndex == bindingIndex)
		{
			return &bindings[index];
		}
	}
	return nullptr;
}

void VulkanRenderCommandList::WriteAccelerationStructureBinding(VkDescriptorSet descriptorSet, const CompiledBinding& binding, RhiResourceHandle resourceHandle) noexcept
{
	VulkanGpuAllocationRecord* const allocation = m_memoryAllocator != nullptr ? m_memoryAllocator->FindAllocationRecord(resourceHandle) : nullptr;
	if (allocation == nullptr || allocation->Native.AccelerationStructure == VK_NULL_HANDLE)
	{
		Diagnostics::Fatal(g_vulkanRenderCommandListLogger, __FILE__, __LINE__, "Vulkan acceleration-structure binding references an unresolved resource.");
	}

	m_descriptorAllocator->WriteAccelerationStructureDescriptor(descriptorSet, binding, allocation->Native.AccelerationStructure);
}

VulkanRenderCommandList::RecordedDescriptorSet* VulkanRenderCommandList::PrepareDescriptorSet(ShaderBindingState& state, std::uint32_t setIndex) noexcept
{
	const auto* layout = state.Layout;
	if (!layout || !m_descriptorAllocator || !m_recordingDescriptorPool)
	{
		return nullptr;
	}
	const auto& layouts = layout->GetDescriptorSetLayouts();
	if (setIndex >= layouts.size())
	{
		return nullptr;
	}
	// A new command buffer keeps the layout but discards the previous recording's sets.
	if (state.DescriptorSets.empty())
	{
		state.DescriptorSets.resize(layouts.size());
	}
	auto& descriptor = state.DescriptorSets[setIndex];
	if (descriptor.Handle == VK_NULL_HANDLE || descriptor.bBound)
	{
		const auto previous = descriptor.Handle;
		const auto requirements = layout->GetDescriptorSetRequirements(setIndex);
		descriptor.Handle = m_recordingDescriptorPool->AllocateSet(layouts[setIndex], requirements);
		if (previous != VK_NULL_HANDLE && descriptor.bBound && descriptor.Handle != VK_NULL_HANDLE)
		{
			CopyDescriptorSet(layout, setIndex, previous, descriptor.Handle);
		}
		descriptor.bBound = false;
	}
	return &descriptor;
}

void VulkanRenderCommandList::CopyDescriptorSet(const VulkanBindingLayout* layout, std::uint32_t setIndex, VkDescriptorSet sourceSet, VkDescriptorSet destinationSet) noexcept
{
	if (m_rhi == nullptr || layout == nullptr || sourceSet == VK_NULL_HANDLE || destinationSet == VK_NULL_HANDLE)
	{
		return;
	}

	std::array<VkCopyDescriptorSet, 32> copies{};
	std::uint32_t copyCount = 0;

	const CompiledBinding* const bindings = layout->GetBindings();
	for (std::size_t bindingIndex = 0; bindingIndex < layout->GetBindingCount(); ++bindingIndex)
	{
		const CompiledBinding& binding = bindings[bindingIndex];
		if (binding.BindingPoint.Set != setIndex || binding.Type == CompiledBindingType::PushConstants || binding.Type == CompiledBindingType::ImmutableSampler)
		{
			continue;
		}

		copies[copyCount++] = VkCopyDescriptorSet{
			.sType = VK_STRUCTURE_TYPE_COPY_DESCRIPTOR_SET,
			.pNext = nullptr,
			.srcSet = sourceSet,
			.srcBinding = binding.BindingPoint.Binding,
			.srcArrayElement = 0,
			.dstSet = destinationSet,
			.dstBinding = binding.BindingPoint.Binding,
			.dstArrayElement = 0,
			.descriptorCount = binding.DescriptorCount
		};

		if (copyCount == copies.size())
		{
			vkUpdateDescriptorSets(m_rhi->GetDevice(), 0, nullptr, copyCount, copies.data());
			copyCount = 0;
		}
	}

	if (copyCount != 0)
	{
		vkUpdateDescriptorSets(m_rhi->GetDevice(), 0, nullptr, copyCount, copies.data());
	}
}

void VulkanRenderCommandList::ResetShaderBindingState(ShaderBindingState& state) noexcept
{
	state.Layout = nullptr;
	state.PipelineLayout = VK_NULL_HANDLE;
	state.DescriptorSets.clear();
}

void VulkanRenderCommandList::FlushShaderDescriptorSets(VkPipelineBindPoint bindPoint, ShaderBindingState& state) noexcept
{
	for (std::uint32_t setIndex = 0; setIndex < state.DescriptorSets.size(); ++setIndex)
	{
		auto& descriptor = state.DescriptorSets[setIndex];
		if (!descriptor.bDirty)
		{
			continue;
		}
		if (state.PipelineLayout != VK_NULL_HANDLE && descriptor.Handle != VK_NULL_HANDLE)
		{
			vkCmdBindDescriptorSets(m_commandBuffer, bindPoint, state.PipelineLayout, setIndex, 1, &descriptor.Handle, 0, nullptr);
		}
		descriptor.bDirty = false;
		descriptor.bBound = true;
	}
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
