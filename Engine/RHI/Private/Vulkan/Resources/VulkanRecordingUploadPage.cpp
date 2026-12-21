#include "Vulkan/Resources/VulkanRecordingUploadPage.h"

#include "Vulkan/Device/VulkanRhi.h"
#include "Vulkan/Memory/VulkanGpuAllocation.h"
#include "Vulkan/Memory/VulkanGpuMemoryAllocator.h"

#include <algorithm>
#include <cstring>
#include <utility>

VulkanRecordingUploadPage::VulkanRecordingUploadPage(VulkanRhi& rhi, VulkanGpuMemoryAllocator& memoryAllocator, std::uint64_t capacityInBytes) noexcept :
	m_memoryAllocator(&memoryAllocator),
	m_capacityInBytes(capacityInBytes)
{
	VkPhysicalDeviceProperties properties{};
	vkGetPhysicalDeviceProperties(rhi.GetPhysicalDevice(), &properties);
	m_alignment = std::max<VkDeviceSize>(properties.limits.minUniformBufferOffsetAlignment, 1);
}

bool VulkanRecordingUploadPage::AddPage(VkDeviceSize capacityInBytes)
{
	const VkBufferCreateInfo createInfo{
		.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
		.pNext = nullptr,
		.flags = 0,
		.size = capacityInBytes,
		.usage = VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT | VK_BUFFER_USAGE_STORAGE_BUFFER_BIT,
		.sharingMode = VK_SHARING_MODE_EXCLUSIVE,
		.queueFamilyIndexCount = 0,
		.pQueueFamilyIndices = nullptr
	};

	constexpr VkDeviceSize minimumAlignment = 1;
	constexpr bool bRecordingSlotOwned = true;
	auto page = m_memoryAllocator->CreateBuffer(
		createInfo,
		RhiMemoryCategory::ConstantBuffer,
		RhiMemoryResidencyClass::HostUpload,
		L"Vulkan Recording Upload Page",
		minimumAlignment,
		bRecordingSlotOwned);
	if (!page || !m_memoryAllocator->MapUploadPage(*page))
	{
		return false;
	}

	m_pages.push_back(std::move(page));
	return true;
}

VulkanRecordingUploadPage::~VulkanRecordingUploadPage() noexcept
{
	for (auto& page : m_pages)
	{
		m_memoryAllocator->QueueDestroyResource(std::move(page));
	}
}

VkDescriptorBufferInfo VulkanRecordingUploadPage::AllocateAndCopy(const void* data, std::uint32_t sizeInBytes) noexcept
{
	if (data == nullptr || sizeInBytes == 0)
	{
		return {};
	}

	const auto alignedOffset = m_cursor.FindRange(m_pages.size(), sizeInBytes, m_alignment,
		[this](std::size_t index) { return m_pages[index]->Native.ResourceSizeInBytes; });
	if (m_cursor.PageIndex == m_pages.size() && !AddPage((std::max)(m_capacityInBytes, static_cast<VkDeviceSize>(sizeInBytes))))
	{
		return {};
	}

	auto& page = *m_pages[m_cursor.PageIndex];
	auto* write = static_cast<std::byte*>(page.CpuMappedAddress) + alignedOffset;
	std::memcpy(write, data, sizeInBytes);
	if (!m_memoryAllocator->FlushUploadPage(page, alignedOffset, sizeInBytes))
	{
		return {};
	}
	m_cursor.UsedBytes = alignedOffset + sizeInBytes;
	return {.buffer = page.Native.Buffer, .offset = alignedOffset, .range = sizeInBytes};
}
