#include "Vulkan/VulkanPCH.h"

#include "Vulkan/Descriptors/VulkanDescriptorWrites.h"
#include "Bindings/RenderBindingLayout.h"
#include "Core/Public/Diagnostics/Verify.h"
#include "Vulkan/Device/VulkanRhi.h"
#include "Vulkan/VulkanTypeConversions.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <format>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_vulkanDescriptorWriterLogger, "RHI.Vulkan.DescriptorAllocator");

static constexpr std::size_t DescriptorWriteChunkCapacity = 64;

static bool WriteChunk(
    VkDevice device,
    VkDescriptorSet descriptorSet,
    const CompiledBinding& binding,
    VkDescriptorType descriptorType,
    std::uint32_t firstDescriptor,
    std::span<const VulkanDescriptorEntry> entries) noexcept
{
	std::array<VkDescriptorImageInfo, DescriptorWriteChunkCapacity> images;
	std::array<VkDescriptorBufferInfo, DescriptorWriteChunkCapacity> buffers;
	std::array<VkAccelerationStructureKHR, DescriptorWriteChunkCapacity> accelerationStructures;
	for (std::size_t index = 0; index < entries.size(); ++index)
	{
		const auto& entry = entries[index];
		if (entry.Type != descriptorType)
		{
			return false;
		}

		switch (descriptorType)
		{
			case VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE:
			case VK_DESCRIPTOR_TYPE_STORAGE_IMAGE:
			case VK_DESCRIPTOR_TYPE_SAMPLER:
				images[index] = entry.Image;
				break;
			case VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER:
			case VK_DESCRIPTOR_TYPE_STORAGE_BUFFER:
				buffers[index] = entry.Buffer;
				break;
			case VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR:
				accelerationStructures[index] = entry.AccelerationStructure;
				break;
			default:
				return false;
		}
	}

	const auto count = static_cast<std::uint32_t>(entries.size());
	const VkWriteDescriptorSetAccelerationStructureKHR accelerationStructureWrite{
	    .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET_ACCELERATION_STRUCTURE_KHR,
	    .accelerationStructureCount = count,
	    .pAccelerationStructures = accelerationStructures.data()};

	const bool bImageEntry = descriptorType == VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE || descriptorType == VK_DESCRIPTOR_TYPE_STORAGE_IMAGE;
	const bool bWritesImages = bImageEntry || descriptorType == VK_DESCRIPTOR_TYPE_SAMPLER;
	const bool bWritesBuffers = descriptorType == VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER || descriptorType == VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
	const VkWriteDescriptorSet write{
	    .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
	    .pNext = descriptorType == VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR ? &accelerationStructureWrite : nullptr,
	    .dstSet = descriptorSet,
	    .dstBinding = binding.BindingPoint.Binding,
	    .dstArrayElement = firstDescriptor,
	    .descriptorCount = count,
	    .descriptorType = descriptorType,
	    .pImageInfo = bWritesImages ? images.data() : nullptr,
	    .pBufferInfo = bWritesBuffers ? buffers.data() : nullptr};
	vkUpdateDescriptorSets(device, 1, &write, 0, nullptr);
	return true;
}

void VulkanDescriptorWrites::Write(VulkanRhi& rhi, VkDescriptorSet descriptorSet, const CompiledBinding& binding, std::span<const VulkanDescriptorEntry> entries) noexcept
{
	const std::string_view bindingName = binding.Name.empty() ? "<unnamed>" : binding.Name;
	if (descriptorSet == VK_NULL_HANDLE || entries.empty())
	{
		const auto failureMessage = std::format("Vulkan binding '{}' requires a descriptor set and at least one descriptor.", bindingName);
		Diagnostics::Fatal(g_vulkanDescriptorWriterLogger, __FILE__, __LINE__, failureMessage);
	}
	if (entries.size() > binding.DescriptorCount || (entries.size() < binding.DescriptorCount && !rhi.GetFeatureStatus().bEnabledPartiallyBoundDescriptorArrays))
	{
		const auto failureMessage = std::format("Vulkan binding '{}' received {} descriptors for {} slots (partially bound arrays {}).",
			bindingName, entries.size(), binding.DescriptorCount, rhi.GetFeatureStatus().bEnabledPartiallyBoundDescriptorArrays ? "enabled" : "disabled");
		Diagnostics::Fatal(g_vulkanDescriptorWriterLogger, __FILE__, __LINE__, failureMessage);
	}

	const VkDescriptorType descriptorType = entries.front().Type;
	if (descriptorType == VK_DESCRIPTOR_TYPE_MAX_ENUM)
	{
		const auto failureMessage = std::format("Vulkan binding '{}' references an empty or released descriptor.", bindingName);
		Diagnostics::Fatal(g_vulkanDescriptorWriterLogger, __FILE__, __LINE__, failureMessage);
	}

	if (VulkanTypeConversions::ToVkDescriptorType(binding.SemanticKind) != descriptorType)
	{
		const auto failureMessage = std::format("Vulkan descriptor kind does not match binding '{}'.", bindingName);
		Diagnostics::Fatal(g_vulkanDescriptorWriterLogger, __FILE__, __LINE__, failureMessage);
	}

	std::size_t firstDescriptor = 0;
	while (firstDescriptor < entries.size())
	{
		const std::size_t descriptorCount = std::min(DescriptorWriteChunkCapacity, entries.size() - firstDescriptor);
		const std::span<const VulkanDescriptorEntry> entryChunk = entries.subspan(firstDescriptor, descriptorCount);

		if (!WriteChunk(rhi.GetDevice(), descriptorSet, binding, descriptorType, static_cast<std::uint32_t>(firstDescriptor), entryChunk))
		{
			const auto failureMessage = std::format("Vulkan binding '{}' contains inconsistent descriptor entries.", bindingName);
			Diagnostics::Fatal(g_vulkanDescriptorWriterLogger, __FILE__, __LINE__, failureMessage);
		}

		firstDescriptor += descriptorCount;
	}
}
