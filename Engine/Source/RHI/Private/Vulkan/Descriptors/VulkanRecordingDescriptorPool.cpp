// Supplies the descriptor sets of one recording slot and reclaims them all when the slot is reused.

#include "Vulkan/Descriptors/VulkanRecordingDescriptorPool.h"

#include "Vulkan/Diagnostics/VulkanResult.h"
#include "Vulkan/Device/VulkanDevice.h"

#include <algorithm>
#include <utility>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_vulkanRecordingDescriptorPoolLogger, "RHI.Vulkan.DescriptorPool");

VulkanRecordingDescriptorPool::VulkanRecordingDescriptorPool(VulkanDevice& device) noexcept :
	m_device(&device)
{
	CreatePool({});
}

VulkanRecordingDescriptorPool::~VulkanRecordingDescriptorPool() noexcept
{
	for (const PoolPage& page : m_pages)
	{
		const auto nativeDevice = m_device->GetNativeDevice();
		vkDestroyDescriptorPool(nativeDevice, page.Pool, nullptr);
	}
}

void VulkanRecordingDescriptorPool::Reset() noexcept
{
	// The recording context waits for its submission token before resetting any page.
	for (PoolPage& page : m_pages)
	{
		const auto nativeDevice = m_device->GetNativeDevice();
		const VkResult result = vkResetDescriptorPool(nativeDevice, page.Pool, 0);
		VulkanResult::RequireSuccess(result, "vkResetDescriptorPool", g_vulkanRecordingDescriptorPoolLogger);
		page.Remaining = page.Capacity;
		page.AllocatedSets = 0;
	}
}

bool VulkanRecordingDescriptorPool::CanAllocate(const PoolPage& page, std::span<const VkDescriptorPoolSize> requirements) noexcept
{
	for (const VkDescriptorPoolSize& requirement : requirements)
	{
		const auto available = std::ranges::find(page.Remaining, requirement.type, &VkDescriptorPoolSize::type);
		const bool bInsufficientDescriptors = available == page.Remaining.end() || available->descriptorCount < requirement.descriptorCount;
		if (bInsufficientDescriptors)
		{
			return false;
		}
	}

	return true;
}

VkDescriptorSet VulkanRecordingDescriptorPool::AllocateSet(VkDescriptorSetLayout layout, std::span<const VkDescriptorPoolSize> requirements) noexcept
{
	const bool bMissingLayout = layout == VK_NULL_HANDLE;
	if (bMissingLayout)
	{
		return VK_NULL_HANDLE;
	}

	for (PoolPage& page : m_pages)
	{
		const bool bCanAllocate = page.AllocatedSets < DescriptorSetsPerPage && CanAllocate(page, requirements);
		if (bCanAllocate)
		{
			auto allocateSet = AllocateSet(page, layout, requirements);
			return allocateSet;
		}
	}

	// Size a new page from the actual layout, never from a shader- or scene-specific array count.
	// An unused page has no set referenced by this recording; prior recordings retired before Reset.
	const auto unusedPage = std::ranges::find(m_pages, 0u, &PoolPage::AllocatedSets);
	const bool bFoundUnusedPage = unusedPage != m_pages.end();
	if (bFoundUnusedPage)
	{
		const auto nativeDevice = m_device->GetNativeDevice();
		vkDestroyDescriptorPool(nativeDevice, unusedPage->Pool, nullptr);
		m_pages.erase(unusedPage);
	}

	CreatePool(requirements);
	auto allocateSet = AllocateSet(m_pages.back(), layout, requirements);
	return allocateSet;
}

VkDescriptorSet VulkanRecordingDescriptorPool::AllocateSet(PoolPage& page, VkDescriptorSetLayout layout, std::span<const VkDescriptorPoolSize> requirements) noexcept
{
	const VkDescriptorSetAllocateInfo allocateInfo{
		.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO,
		.pNext = nullptr,
		.descriptorPool = page.Pool,
		.descriptorSetCount = 1,
		.pSetLayouts = &layout};

	VkDescriptorSet descriptorSet = VK_NULL_HANDLE;
	const auto nativeDevice = m_device->GetNativeDevice();
	const VkResult result = vkAllocateDescriptorSets(nativeDevice, &allocateInfo, &descriptorSet);
	VulkanResult::RequireSuccess(result, "vkAllocateDescriptorSets", g_vulkanRecordingDescriptorPoolLogger);

	for (const VkDescriptorPoolSize& requirement : requirements)
	{
		auto available = std::ranges::find(page.Remaining, requirement.type, &VkDescriptorPoolSize::type);
		available->descriptorCount -= requirement.descriptorCount;
	}

	++page.AllocatedSets;
	return descriptorSet;
}

void VulkanRecordingDescriptorPool::CreatePool(std::span<const VkDescriptorPoolSize> requirements) noexcept
{
	PoolPage page;

	page.Capacity = {
		{.type = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, .descriptorCount = 1024},
		{.type = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, .descriptorCount = 1024},
		{.type = VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, .descriptorCount = 1024},
		{.type = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, .descriptorCount = 512},
		{.type = VK_DESCRIPTOR_TYPE_SAMPLER, .descriptorCount = 256}};

	const bool bGetRayTracingCapabilities = static_cast<bool>(m_device->GetRayTracingCapabilities().bSupportsAccelerationStructure);
	if (bGetRayTracingCapabilities)
	{
		page.Capacity.push_back({.type = VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, .descriptorCount = 128});
	}

	for (const VkDescriptorPoolSize& requirement : requirements)
	{
		auto capacity = std::ranges::find(page.Capacity, requirement.type, &VkDescriptorPoolSize::type);
		const bool bMissingCapacity = capacity == page.Capacity.end();
		if (bMissingCapacity)
		{
			page.Capacity.push_back(requirement);
		}
		else
		{
			capacity->descriptorCount = std::max(capacity->descriptorCount, requirement.descriptorCount);
		}
	}

	page.Remaining = page.Capacity;

	const VkDescriptorPoolCreateInfo createInfo{
		.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO,
		.pNext = nullptr,
		.flags = 0,
		.maxSets = DescriptorSetsPerPage,
		.poolSizeCount = static_cast<std::uint32_t>(page.Capacity.size()),
		.pPoolSizes = page.Capacity.data()};

	const auto nativeDevice = m_device->GetNativeDevice();
	const VkResult result = vkCreateDescriptorPool(nativeDevice, &createInfo, nullptr, &page.Pool);
	VulkanResult::RequireSuccess(result, "vkCreateDescriptorPool", g_vulkanRecordingDescriptorPoolLogger);
	m_pages.push_back(std::move(page));
}
