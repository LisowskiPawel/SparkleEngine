#include "Vulkan/VulkanPCH.h"

#include "Vulkan/Descriptors/VulkanDescriptorWrites.h"
#include "Bindings/RenderBindingLayout.h"
#include "Core/Public/Diagnostics/Verify.h"
#include "Vulkan/VulkanTypeConversions.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <format>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_vulkanDescriptorWriterLogger, "RHI.Vulkan.DescriptorAllocator");

static constexpr std::size_t DescriptorWriteChunkCapacity = 64;

struct DescriptorWriteChunk final
{
	std::array<VkDescriptorImageInfo, DescriptorWriteChunkCapacity> ImageInfos;
	std::array<VkDescriptorBufferInfo, DescriptorWriteChunkCapacity> BufferInfos;
	std::array<VkAccelerationStructureKHR, DescriptorWriteChunkCapacity> AccelerationStructures;
	std::uint32_t Count = 0;
};

static bool BuildWriteChunk(std::span<const VulkanDescriptorEntry> entries, VkDescriptorType descriptorType, DescriptorWriteChunk& outChunk) noexcept
{
	outChunk.Count = static_cast<std::uint32_t>(entries.size());
	for (std::size_t index = 0; index < entries.size(); ++index)
	{
		const VulkanDescriptorEntry& entry = entries[index];
		if (entry.Type != descriptorType)
		{
			return false;
		}

		switch (descriptorType)
		{
			case VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE:
			case VK_DESCRIPTOR_TYPE_STORAGE_IMAGE:
			case VK_DESCRIPTOR_TYPE_SAMPLER:
				outChunk.ImageInfos[index] = entry.Image;
				break;

			case VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR:
				outChunk.AccelerationStructures[index] = entry.AccelerationStructure;
				break;

			case VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER:
			case VK_DESCRIPTOR_TYPE_STORAGE_BUFFER:
				outChunk.BufferInfos[index] = entry.Buffer;
				break;
			case VK_DESCRIPTOR_TYPE_MAX_ENUM:
			default:
				return false;
		}
	}

	return true;
}

static void CommitWriteChunk(
    VkDevice device,
    VkDescriptorSet descriptorSet,
    const CompiledBinding& binding,
    VkDescriptorType descriptorType,
    std::uint32_t firstDescriptor,
    const DescriptorWriteChunk& chunk) noexcept
{
	const VkWriteDescriptorSetAccelerationStructureKHR accelerationStructureWrite{
	    .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET_ACCELERATION_STRUCTURE_KHR,
	    .pNext = nullptr,
	    .accelerationStructureCount = chunk.Count,
	    .pAccelerationStructures = chunk.AccelerationStructures.data()};

	const bool bImageEntry = descriptorType == VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE || descriptorType == VK_DESCRIPTOR_TYPE_STORAGE_IMAGE;
	const bool bWritesImages = bImageEntry || (descriptorType == VK_DESCRIPTOR_TYPE_SAMPLER);
	const bool bWritesBuffers = descriptorType == VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER || descriptorType == VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;

	const VkWriteDescriptorSet write{
	    .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
	    .pNext = descriptorType == VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR ? &accelerationStructureWrite : nullptr,
	    .dstSet = descriptorSet,
	    .dstBinding = binding.BindingPoint.Binding,
	    .dstArrayElement = firstDescriptor,
	    .descriptorCount = chunk.Count,
	    .descriptorType = descriptorType,
	    .pImageInfo = bWritesImages ? chunk.ImageInfos.data() : nullptr,
	    .pBufferInfo = bWritesBuffers ? chunk.BufferInfos.data() : nullptr,
	    .pTexelBufferView = nullptr};

	vkUpdateDescriptorSets(device, 1, &write, 0, nullptr);
}

void VulkanDescriptorWrites::Write(VkDevice device, VkDescriptorSet descriptorSet, const CompiledBinding& binding, std::span<const VulkanDescriptorEntry> entries) noexcept
{
	const char* const bindingName = binding.Name.empty() ? "<unnamed>" : binding.Name.c_str();
	if (descriptorSet == VK_NULL_HANDLE || entries.empty())
	{
		const auto failureMessage = std::format("Vulkan binding '{}' requires a descriptor set and at least one descriptor.", bindingName);
		Diagnostics::Fatal(g_vulkanDescriptorWriterLogger, __FILE__, __LINE__, failureMessage);
	}
	if (entries.size() > binding.DescriptorCount)
	{
		const auto failureMessage = std::format("Vulkan binding '{}' received {} descriptors; its capacity is {}.", bindingName, entries.size(), binding.DescriptorCount);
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

		DescriptorWriteChunk chunk{};
		if (!BuildWriteChunk(entryChunk, descriptorType, chunk))
		{
			const auto failureMessage = std::format("Vulkan binding '{}' contains inconsistent descriptor entries.", bindingName);
			Diagnostics::Fatal(g_vulkanDescriptorWriterLogger, __FILE__, __LINE__, failureMessage);
		}

		CommitWriteChunk(device, descriptorSet, binding, descriptorType, static_cast<std::uint32_t>(firstDescriptor), chunk);
		firstDescriptor += chunk.Count;
	}
}
