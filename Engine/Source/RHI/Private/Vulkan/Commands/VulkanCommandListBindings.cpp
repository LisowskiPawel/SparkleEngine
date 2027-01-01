// Writes recorded bindings into the descriptor sets of the pass and binds them before its commands.

#include "Vulkan/Commands/VulkanCommandList.h"

#include "Vulkan/Descriptors/VulkanDescriptorAllocator.h"
#include "Vulkan/Descriptors/VulkanRecordingDescriptorPool.h"
#include "Vulkan/Memory/VulkanGpuAllocation.h"
#include "Vulkan/Pipeline/VulkanBindingLayout.h"
#include "Core/Public/Diagnostics/Logger.h"
#include "Core/Public/Diagnostics/Verify.h"

#include <algorithm>
#include <format>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_vulkanCommandListLogger, "RHI.Vulkan.CommandList");

VulkanCommandList::ShaderBindingState& VulkanCommandList::GetShaderBindingState(RhiBindPoint bindPoint) noexcept
{
	switch (bindPoint)
	{
		case RhiBindPoint::Graphics:
			return m_graphicsBindings;
		case RhiBindPoint::Compute:
			return m_computeBindings;
		case RhiBindPoint::RayTracing:
			return m_rayTracingBindings;
	}

	Diagnostics::Fatal(g_vulkanCommandListLogger, __FILE__, __LINE__, "Unknown shader bind point.");
}

void VulkanCommandList::SetBindingLayout(RhiBindPoint bindPoint, const RhiBindingLayout& bindingLayout) noexcept
{
	auto& state = GetShaderBindingState(bindPoint);
	state.Layout = &static_cast<const VulkanBindingLayout&>(bindingLayout);
	const auto& layouts = state.Layout->GetDescriptorSetLayouts();

	// Each pass supplies a complete binding set. Draws and dispatches may reuse it after it is bound.
	const auto layoutCount = layouts.size();
	state.DescriptorSets.resize(layoutCount);
	for (std::uint32_t index = 0; index < layouts.size(); ++index)
	{
		const auto requirements = state.Layout->GetDescriptorSetRequirements(index);
		state.DescriptorSets[index] = m_recordingDescriptorPool.AllocateSet(layouts[index], requirements);
	}

	state.bPending = true;
}

void VulkanCommandList::ResetBoundState() noexcept
{
	EndRasterPass();
	ResetShaderBindingState(m_graphicsBindings);
	ResetShaderBindingState(m_computeBindings);
	ResetShaderBindingState(m_rayTracingBindings);
	RhiCommandList::ResetBoundState();
}

VulkanCommandList::BindingTarget VulkanCommandList::ResolveBindingTarget(RhiBindPoint bindPoint, std::uint32_t bindingIndex) noexcept
{
	const auto& state = GetShaderBindingState(bindPoint);
	const auto* binding = FindBindingByIndex(state.Layout, bindingIndex);
	const bool bMissingBinding = binding == nullptr;
	if (bMissingBinding)
	{
		return {};
	}

	const std::uint32_t setIndex = binding->BindingPoint.Set;
	const bool bSkipSet = !state.bPending || setIndex >= state.DescriptorSets.size();
	if (bSkipSet)
	{
		Diagnostics::Fatal(g_vulkanCommandListLogger, __FILE__, __LINE__, "Vulkan command binding could not prepare its descriptor set.");
	}

	VulkanCommandList::BindingTarget bindingTarget = {.Binding = binding, .DescriptorSet = state.DescriptorSets[setIndex]};
	return bindingTarget;
}

bool VulkanCommandList::RecordConstantBuffer(RhiBindPoint bindPoint, std::uint32_t bindingIndex, const GpuAllocationRecord& page, std::uint64_t offsetInBytes, std::uint32_t sizeInBytes) noexcept
{
	const auto target = ResolveBindingTarget(bindPoint, bindingIndex);
	const bool bInvalidBinding = target.Binding == nullptr || target.Binding->Type != RhiBindingType::ConstantBuffer;
	if (bInvalidBinding)
	{
		return false;
	}

	const VkBuffer buffer = static_cast<const VulkanGpuAllocationRecord&>(page).Native.Buffer;
	const VulkanDescriptorEntry entry{.Type = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, .Buffer = {.buffer = buffer, .offset = offsetInBytes, .range = sizeInBytes}};
	WriteVulkanDescriptors(m_device, target.DescriptorSet, *target.Binding, std::span(&entry, 1));

	return true;
}

void VulkanCommandList::BindAccelerationStructure(RhiBindPoint bindPoint, std::uint32_t bindingIndex, RhiResourceHandle resource) noexcept
{
	const auto target = ResolveBindingTarget(bindPoint, bindingIndex);
	const bool bMissingBinding = target.Binding == nullptr;
	if (bMissingBinding)
	{
		return;
	}

	VulkanRecordingResource native;
	const bool bInvalidResource = !ResolveResource(resource, native) || native.AccelerationStructure == VK_NULL_HANDLE;
	if (bInvalidResource)
	{
		Diagnostics::Fatal(g_vulkanCommandListLogger, __FILE__, __LINE__, "Vulkan acceleration-structure binding references an unresolved resource.");
	}

	const VulkanDescriptorEntry entry{.Type = VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, .AccelerationStructure = native.AccelerationStructure};
	WriteVulkanDescriptors(m_device, target.DescriptorSet, *target.Binding, std::span(&entry, 1));
}

void VulkanCommandList::BindDescriptorTable(RhiBindPoint bindPoint, std::uint32_t bindingIndex, RhiDescriptorTableHandle tableBinding) noexcept
{
	const auto target = ResolveBindingTarget(bindPoint, bindingIndex);
	const bool bInvalidBinding = target.Binding == nullptr || target.Binding->Type == RhiBindingType::ImmutableSampler;
	if (bInvalidBinding)
	{
		return;
	}

	const auto table = m_descriptorAllocator.ResolveRecordingTable(tableBinding);
	const bool bMissingTable = table == nullptr;
	if (bMissingTable)
	{
		const auto failureMessage = std::format("Vulkan descriptor-table binding '{}' references table {:#x}, which the recording snapshot does not hold.", target.Binding->Name, tableBinding.Value);
		Diagnostics::Fatal(g_vulkanCommandListLogger, __FILE__, __LINE__, failureMessage);
	}

	const auto tableSize = table->size();
	const auto descriptorCount = std::min<std::size_t>(tableSize, target.Binding->DescriptorCount);
	WriteVulkanDescriptors(m_device, target.DescriptorSet, *target.Binding, std::span(*table).first(descriptorCount));
}

void VulkanCommandList::BindDescriptorTable(RhiBindPoint bindPoint, std::uint32_t bindingIndex, RhiGpuDescriptorHandle baseDescriptor) noexcept
{
	const auto target = ResolveBindingTarget(bindPoint, bindingIndex);
	const bool bHasBinding = target.Binding != nullptr;
	if (bHasBinding)
	{
		const auto entry = m_descriptorAllocator.ResolveRecordingDescriptor(baseDescriptor);
		WriteVulkanDescriptors(m_device, target.DescriptorSet, *target.Binding, std::span(&entry, 1));
	}
}

const RhiBindingLayoutItem* VulkanCommandList::FindBindingByIndex(const VulkanBindingLayout* layout, std::uint32_t bindingIndex) noexcept
{
	const auto bindings = layout ? layout->GetBindings() : std::span<const RhiBindingLayoutItem>{};
	const auto bindingByIndex = bindingIndex < bindings.size() ? &bindings[bindingIndex] : nullptr;
	return bindingByIndex;
}

void VulkanCommandList::ResetShaderBindingState(ShaderBindingState& state) noexcept
{
	state.Layout = nullptr;
	state.PipelineLayout = VK_NULL_HANDLE;
	state.DescriptorSets.clear();
	state.bPending = false;
}

void VulkanCommandList::FlushShaderDescriptorSets(VkPipelineBindPoint bindPoint, ShaderBindingState& state) noexcept
{
	if (!state.bPending)
	{
		return;
	}

	const bool bDescriptorSetsEmpty = state.DescriptorSets.empty();
	if (!bDescriptorSetsEmpty)
	{
		const auto count = static_cast<std::uint32_t>(state.DescriptorSets.size());
		auto* const descriptorSetsData = state.DescriptorSets.data();
		vkCmdBindDescriptorSets(m_commandBuffer, bindPoint, state.PipelineLayout, 0, count, descriptorSetsData, 0, nullptr);
	}

	state.bPending = false;
}
