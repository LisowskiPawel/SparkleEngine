#include "Vulkan/Commands/VulkanRecordingUploadAllocator.h"

#include "Vulkan/Device/VulkanDevice.h"
#include "Vulkan/Memory/VulkanGpuAllocation.h"
#include "Vulkan/Memory/VulkanGpuMemoryAllocator.h"

#include <algorithm>
#include <utility>

VulkanRecordingUploadAllocator::VulkanRecordingUploadAllocator(VulkanDevice& device, VulkanGpuMemoryAllocator& memoryAllocator, std::uint64_t capacityInBytes) noexcept :
	m_memoryAllocator(&memoryAllocator),
	m_capacityInBytes(capacityInBytes)
{
	VkPhysicalDeviceProperties properties{};
	vkGetPhysicalDeviceProperties(device.GetPhysicalDevice(), &properties);
	m_alignment = std::max<VkDeviceSize>(properties.limits.minUniformBufferOffsetAlignment, 1);
}

bool VulkanRecordingUploadAllocator::AddPage(VkDeviceSize capacityInBytes)
{
	const VkBufferCreateInfo createInfo{.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO, .size = capacityInBytes, .usage = VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT | VK_BUFFER_USAGE_STORAGE_BUFFER_BIT};
	const VulkanMemoryRequest request{.ResidencyClass = RhiMemoryResidencyClass::HostUpload, .bRecordingSlotOwned = true};
	auto page = m_memoryAllocator->CreateBuffer(createInfo, request, L"Vulkan Recording Upload Page");
	if (!page)
	{
		return false;
	}
	m_pages.push_back(std::move(page));
	return true;
}

VulkanRecordingUploadAllocator::~VulkanRecordingUploadAllocator() noexcept
{
	for (auto& page : m_pages)
	{
		m_memoryAllocator->QueueDestroyResource(std::move(page));
	}
}

VkDescriptorBufferInfo VulkanRecordingUploadAllocator::AllocateAndCopy(const void* data, std::uint32_t sizeInBytes) noexcept
{
	if (data == nullptr || sizeInBytes == 0)
	{
		return {};
	}

	const auto alignedOffset = m_cursor.FindRange(m_pages.size(), sizeInBytes, m_alignment, [this](std::size_t index) { return m_pages[index]->Native.ResourceSizeInBytes; });
	if (m_cursor.PageIndex == m_pages.size() && !AddPage((std::max)(m_capacityInBytes, static_cast<VkDeviceSize>(sizeInBytes))))
	{
		return {};
	}

	auto& page = *m_pages[m_cursor.PageIndex];
	if (!m_memoryAllocator->WriteAllocation(page, data, sizeInBytes, alignedOffset))
	{
		return {};
	}
	m_cursor.UsedBytes = alignedOffset + sizeInBytes;
	return {.buffer = page.Native.Buffer, .offset = alignedOffset, .range = sizeInBytes};
}
