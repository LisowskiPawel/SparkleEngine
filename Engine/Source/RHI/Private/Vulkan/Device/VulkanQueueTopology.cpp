// Chooses which Vulkan queues of an adapter serve graphics, compute and copy work.

#include "Vulkan/VulkanPCH.h"

#include "Vulkan/Device/VulkanQueueTopology.h"

#include <bit>
#include <limits>

class VulkanQueueSelection final
{
public:
	static bool SupportsQueueWork(VkQueueFlags flags, RhiQueueType queueType) noexcept
	{
		switch (queueType)
		{
			case RhiQueueType::Graphics:
			{
				const bool bGraphicsSupported = (flags & VK_QUEUE_GRAPHICS_BIT) != 0;
				return bGraphicsSupported;
			}

			case RhiQueueType::Compute:
			{
				const bool bComputeSupported = (flags & VK_QUEUE_COMPUTE_BIT) != 0;
				return bComputeSupported;
			}

			case RhiQueueType::Copy:
			{
				const bool bTransferSupported = (flags & (VK_QUEUE_TRANSFER_BIT | VK_QUEUE_GRAPHICS_BIT | VK_QUEUE_COMPUTE_BIT)) != 0;
				return bTransferSupported;
			}

			default:
				return false;
		}
	}

	static std::uint32_t QueueSpecializationScore(VkQueueFlags flags, RhiQueueType queueType) noexcept
	{
		const bool bIsGraphics = queueType == RhiQueueType::Graphics;
		if (bIsGraphics)
		{
			return 0;
		}

		std::uint32_t score = std::popcount(static_cast<std::uint32_t>(flags));
		const bool bSupportsGraphics = (flags & VK_QUEUE_GRAPHICS_BIT) != 0;
		const bool bSupportsCompute = (flags & VK_QUEUE_COMPUTE_BIT) != 0;
		const bool bCopyOnComputeQueue = queueType == RhiQueueType::Copy && bSupportsCompute;
		if (bSupportsGraphics)
		{
			score += 100;
		}
		else if (bCopyOnComputeQueue)
		{
			score += 50;
		}

		return score;
	}

	static VulkanQueueLocation SelectUnusedQueue(std::span<const VkQueueFamilyProperties> families, std::vector<std::uint32_t>& usedQueueCounts, RhiQueueType queueType) noexcept
	{
		std::uint32_t selectedFamily = UINT32_MAX;
		std::uint32_t selectedScore = std::numeric_limits<std::uint32_t>::max();
		for (std::uint32_t familyIndex = 0; familyIndex < families.size(); ++familyIndex)
		{
			const VkQueueFamilyProperties& family = families[familyIndex];
			const bool bSkipFamily = !SupportsQueueWork(family.queueFlags, queueType) || usedQueueCounts[familyIndex] >= family.queueCount;
			if (bSkipFamily)
			{
				continue;
			}

			const std::uint32_t score = QueueSpecializationScore(family.queueFlags, queueType);
			const bool bScoreBelowLimit = score < selectedScore;
			if (bScoreBelowLimit)
			{
				selectedFamily = familyIndex;
				selectedScore = score;
			}
		}

		const bool bSelectedFamilyMatches = selectedFamily == UINT32_MAX;
		if (bSelectedFamilyMatches)
		{
			return {};
		}

		auto unusedQueue = VulkanQueueLocation{.FamilyIndex = selectedFamily, .QueueIndex = usedQueueCounts[selectedFamily]++};
		return unusedQueue;
	}

	static VulkanQueueLocation SelectFallbackQueue(std::span<const VkQueueFamilyProperties> families, RhiQueueType queueType, std::span<const VulkanQueueLocation> selectedLocations) noexcept
	{
		for (auto location = selectedLocations.rbegin(); location != selectedLocations.rend(); ++location)
		{
			const bool bCanUseQueue = location->IsValid() && SupportsQueueWork(families[location->FamilyIndex].queueFlags, queueType);
			if (bCanUseQueue)
			{
				return *location;
			}
		}

		return {};
	}
};

VulkanQueueTopology VulkanQueueTopology::Select(VkPhysicalDevice physicalDevice)
{
	VulkanQueueTopology topology;
	const bool bMissingPhysicalDevice = physicalDevice == VK_NULL_HANDLE;
	if (bMissingPhysicalDevice)
	{
		return topology;
	}

	std::uint32_t familyCount = 0;
	vkGetPhysicalDeviceQueueFamilyProperties(physicalDevice, &familyCount, nullptr);

	std::vector<VkQueueFamilyProperties> families(familyCount);
	auto* const familiesData = families.data();
	vkGetPhysicalDeviceQueueFamilyProperties(physicalDevice, &familyCount, familiesData);
	std::vector<std::uint32_t> usedQueueCounts(familyCount, 0);

	topology.m_locations[RhiQueueTypeToIndex(RhiQueueType::Graphics)] = VulkanQueueSelection::SelectUnusedQueue(families, usedQueueCounts, RhiQueueType::Graphics);

	for (const RhiQueueType queueType : {RhiQueueType::Compute, RhiQueueType::Copy})
	{
		VulkanQueueLocation& location = topology.m_locations[RhiQueueTypeToIndex(queueType)];
		location = VulkanQueueSelection::SelectUnusedQueue(families, usedQueueCounts, queueType);
		const bool bInvalidLocation = !location.IsValid();
		if (bInvalidLocation)
		{
			location = VulkanQueueSelection::SelectFallbackQueue(families, queueType, topology.m_locations);
		}
	}

	for (std::uint32_t familyIndex = 0; familyIndex < usedQueueCounts.size(); ++familyIndex)
	{
		const bool bHasUsedQueueCounts = usedQueueCounts[familyIndex] != 0;
		if (bHasUsedQueueCounts)
		{
			topology.m_familyRequests.push_back(VulkanQueueFamilyRequest{.FamilyIndex = familyIndex, .QueueCount = usedQueueCounts[familyIndex]});
			topology.m_familyIndices.push_back(familyIndex);
		}
	}

	return topology;
}

const VulkanQueueLocation& VulkanQueueTopology::Get(RhiQueueType queueType) const noexcept
{
	auto& vulkanQueueLocation = m_locations[RhiQueueTypeToIndex(queueType)];
	return vulkanQueueLocation;
}

bool VulkanQueueTopology::Supports(RhiQueueType queueType) const noexcept
{
	const bool bSupports = Get(queueType).IsValid();
	return bSupports;
}

bool VulkanQueueTopology::HasIndependentQueue(RhiQueueType queueType) const noexcept
{
	const bool bUnsupportedQueue = !Supports(queueType);
	if (bUnsupportedQueue)
	{
		return false;
	}

	const bool bIndependentQueue = queueType == RhiQueueType::Graphics || Get(queueType) != Get(RhiQueueType::Graphics);
	return bIndependentQueue;
}
