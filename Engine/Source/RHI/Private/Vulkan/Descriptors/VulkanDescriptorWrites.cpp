// Writes resolved descriptors into one binding of a Vulkan descriptor set.

#include "Vulkan/Descriptors/VulkanDescriptorWrites.h"
#include "RHI/Public/Bindings/RhiBindingLayout.h"
#include "Core/Public/Diagnostics/Verify.h"
#include "Vulkan/Device/VulkanDevice.h"
#include "Vulkan/VulkanTypeConversions.h"

#include <algorithm>
#include <array>
#include <format>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_vulkanDescriptorWriterLogger, "RHI.Vulkan.DescriptorAllocator");

static constexpr std::size_t DescriptorWriteChunkCapacity = 64;

static bool WriteChunk(
	VkDevice nativeDevice,
	VkDescriptorSet descriptorSet,
	const RhiBindingLayoutItem& binding,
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
		const bool bTypeDiffers = entry.Type != descriptorType;
		if (bTypeDiffers)
		{
			return false;
		}

		switch (descriptorType)
		{
			case VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE:
			case VK_DESCRIPTOR_TYPE_STORAGE_IMAGE:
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
	const bool bWritesBuffers = descriptorType == VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER || descriptorType == VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;

	const VkWriteDescriptorSet write{
		.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
		.pNext = descriptorType == VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR ? &accelerationStructureWrite : nullptr,
		.dstSet = descriptorSet,
		.dstBinding = binding.BindingPoint.Binding,
		.dstArrayElement = firstDescriptor,
		.descriptorCount = count,
		.descriptorType = descriptorType,
		.pImageInfo = bImageEntry ? images.data() : nullptr,
		.pBufferInfo = bWritesBuffers ? buffers.data() : nullptr};
	vkUpdateDescriptorSets(nativeDevice, 1, &write, 0, nullptr);
	return true;
}

void WriteVulkanDescriptors(const VulkanDevice& device, VkDescriptorSet descriptorSet, const RhiBindingLayoutItem& binding, std::span<const VulkanDescriptorEntry> entries) noexcept
{
	const bool bEmptySet = descriptorSet == VK_NULL_HANDLE || entries.empty();
	if (bEmptySet)
	{
		const auto failureMessage = std::format("Vulkan binding '{}' requires a descriptor set and at least one descriptor.", binding.Name);
		Diagnostics::Fatal(g_vulkanDescriptorWriterLogger, __FILE__, __LINE__, failureMessage);
	}

	const bool bMissingDescriptors = entries.size() < binding.DescriptorCount && !device.GetFeatureStatus().bEnabledPartiallyBoundDescriptorArrays;
	const bool bInvalidEntries = entries.size() > binding.DescriptorCount || bMissingDescriptors;
	if (bInvalidEntries)
	{
		const auto entryCount = entries.size();
		const auto failureMessage = std::format(
			"Vulkan binding '{}' received {} descriptors for {} slots (partially bound arrays {}).",
			binding.Name,
			entryCount,
			binding.DescriptorCount,
			device.GetFeatureStatus().bEnabledPartiallyBoundDescriptorArrays ? "enabled" : "disabled");
		Diagnostics::Fatal(g_vulkanDescriptorWriterLogger, __FILE__, __LINE__, failureMessage);
	}

	const VkDescriptorType descriptorType = entries.front().Type;
	const bool bDescriptorTypeMatches = descriptorType == VK_DESCRIPTOR_TYPE_MAX_ENUM;
	if (bDescriptorTypeMatches)
	{
		const auto failureMessage = std::format("Vulkan binding '{}' references an empty or released descriptor.", binding.Name);
		Diagnostics::Fatal(g_vulkanDescriptorWriterLogger, __FILE__, __LINE__, failureMessage);
	}

	const bool bToVkDescriptorTypeDiffers = VulkanTypeConversions::ToVkDescriptorType(binding.SemanticKind) != descriptorType;
	if (bToVkDescriptorTypeDiffers)
	{
		const auto failureMessage = std::format("Vulkan descriptor kind does not match binding '{}'.", binding.Name);
		Diagnostics::Fatal(g_vulkanDescriptorWriterLogger, __FILE__, __LINE__, failureMessage);
	}

	std::size_t firstDescriptor = 0;
	while (firstDescriptor < entries.size())
	{
		const std::size_t descriptorCount = std::min(DescriptorWriteChunkCapacity, entries.size() - firstDescriptor);
		const std::span<const VulkanDescriptorEntry> entryChunk = entries.subspan(firstDescriptor, descriptorCount);

		const auto nativeDevice = device.GetNativeDevice();
		const bool bWritten = WriteChunk(nativeDevice, descriptorSet, binding, descriptorType, static_cast<std::uint32_t>(firstDescriptor), entryChunk);
		if (!bWritten)
		{
			const auto failureMessage = std::format("Vulkan binding '{}' contains inconsistent descriptor entries.", binding.Name);
			Diagnostics::Fatal(g_vulkanDescriptorWriterLogger, __FILE__, __LINE__, failureMessage);
		}

		firstDescriptor += descriptorCount;
	}
}
