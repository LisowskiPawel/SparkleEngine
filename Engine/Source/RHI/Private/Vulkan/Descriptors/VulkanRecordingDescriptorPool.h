// Supplies the descriptor sets of one recording slot and reclaims them all when the slot is reused.

#pragma once

#include "Vulkan/VulkanIncludes.h"

#include <cstdint>
#include <span>
#include <vector>

class VulkanDevice;

class VulkanRecordingDescriptorPool final
{
public:
	explicit VulkanRecordingDescriptorPool(const VulkanDevice& device) noexcept;
	~VulkanRecordingDescriptorPool() noexcept;

	VulkanRecordingDescriptorPool(const VulkanRecordingDescriptorPool&) = delete;
	VulkanRecordingDescriptorPool& operator=(const VulkanRecordingDescriptorPool&) = delete;
	VulkanRecordingDescriptorPool(VulkanRecordingDescriptorPool&&) = delete;
	VulkanRecordingDescriptorPool& operator=(VulkanRecordingDescriptorPool&&) = delete;

	void Reset() noexcept;
	VkDescriptorSet AllocateSet(VkDescriptorSetLayout layout, std::span<const VkDescriptorPoolSize> requirements) noexcept;

	VkDescriptorPool GetNativePool() const noexcept
	{
		auto nativePool = m_pages.front().Pool;
		return nativePool;
	}

private:
	static constexpr std::uint32_t DescriptorSetsPerPage = 256;

	struct PoolPage final
	{
		VkDescriptorPool Pool = VK_NULL_HANDLE;
		std::vector<VkDescriptorPoolSize> Capacity;
		std::vector<VkDescriptorPoolSize> Remaining;
		std::uint32_t AllocatedSets = 0;
	};

	void CreatePool(std::span<const VkDescriptorPoolSize> requirements) noexcept;
	static bool CanAllocate(const PoolPage& page, std::span<const VkDescriptorPoolSize> requirements) noexcept;
	VkDescriptorSet AllocateSet(PoolPage& page, VkDescriptorSetLayout layout, std::span<const VkDescriptorPoolSize> requirements) noexcept;

	const VulkanDevice& m_device;
	std::vector<PoolPage> m_pages;
};
