#include <vk_mem_alloc.h>

#include "Vulkan/Memory/VulkanGpuMemoryAllocator.h"

#include "Core/Public/Strings/StringUtils.h"
#include "Memory/RhiRecordingResourceSnapshot.h"
#include "Vulkan/Diagnostics/VulkanResult.h"
#include "Vulkan/Device/VulkanDevice.h"

#include <algorithm>
#include <cstddef>
#include <cstring>
#include <string>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_vulkanMemoryLogger, "RHI.Vulkan.Memory");

struct VulkanGpuMemoryAllocator::RecordingReadView final
{
	explicit RecordingReadView(std::size_t capacity) :
		Resources(capacity)
	{
	}

	RhiRecordingResourceSnapshot Resources;
	std::vector<const VulkanGpuAllocationRecord*> Records;
};

static VmaAllocationCreateInfo ResolveAllocationCreateInfo(RhiMemoryResidencyClass residencyClass) noexcept
{
	switch (residencyClass)
	{
		case RhiMemoryResidencyClass::HostUpload:
			return {.flags = VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT | VMA_ALLOCATION_CREATE_MAPPED_BIT, .usage = VMA_MEMORY_USAGE_AUTO_PREFER_HOST};
		case RhiMemoryResidencyClass::HostReadback:
			return {.flags = VMA_ALLOCATION_CREATE_HOST_ACCESS_RANDOM_BIT | VMA_ALLOCATION_CREATE_MAPPED_BIT, .usage = VMA_MEMORY_USAGE_AUTO_PREFER_HOST};
		case RhiMemoryResidencyClass::DeviceLocal:
		default:
			return {.usage = VMA_MEMORY_USAGE_AUTO_PREFER_DEVICE};
	}
}

static VkImageAspectFlags ResolveImageAspectMask(VkFormat format) noexcept
{
	switch (format)
	{
		case VK_FORMAT_D16_UNORM:
		case VK_FORMAT_D32_SFLOAT:
			return VK_IMAGE_ASPECT_DEPTH_BIT;
		case VK_FORMAT_D24_UNORM_S8_UINT:
		case VK_FORMAT_D32_SFLOAT_S8_UINT:
			return VK_IMAGE_ASPECT_DEPTH_BIT | VK_IMAGE_ASPECT_STENCIL_BIT;
		default:
			return VK_IMAGE_ASPECT_COLOR_BIT;
	}
}

VulkanGpuMemoryAllocator::VulkanGpuMemoryAllocator(VulkanDevice& device) noexcept :
	m_device(device)
{
	VmaAllocatorCreateFlags allocatorFlags = m_device.GetFeatureStatus().bEnabledMemoryBudget ? VMA_ALLOCATOR_CREATE_EXT_MEMORY_BUDGET_BIT : 0;
	if (m_device.GetRayTracingCapabilities().bSupportsAccelerationStructure)
	{
		allocatorFlags |= VMA_ALLOCATOR_CREATE_BUFFER_DEVICE_ADDRESS_BIT;
	}

	const VmaAllocatorCreateInfo allocatorCreateInfo{
		.flags = allocatorFlags,
		.physicalDevice = m_device.GetPhysicalDevice(),
		.device = m_device.GetNativeDevice(),
		.instance = m_device.GetInstance(),
		.vulkanApiVersion = std::min(m_device.GetAdapterInfo().ApiVersion, static_cast<std::uint32_t>(VK_API_VERSION_1_3))
	};

	const VkResult result = vmaCreateAllocator(&allocatorCreateInfo, &m_allocator);
	VulkanResult::RequireSuccess(result, "vmaCreateAllocator", g_vulkanMemoryLogger);
}

VulkanGpuMemoryAllocator::~VulkanGpuMemoryAllocator() noexcept
{
	// The published view references lifetimes inside the pending records.
	m_recordingResources.store(nullptr, std::memory_order_release);
	m_pendingReleases.clear();
	m_pendingMemoryBlockReleases.clear();
	vmaDestroyAllocator(m_allocator);
}

void VulkanGpuMemoryAllocator::SetCurrentFrameIndex(std::uint32_t frameIndex) noexcept
{
	m_owner.AssertAccess();
	vmaSetCurrentFrameIndex(m_allocator, frameIndex);
}

VkMemoryRequirements VulkanGpuMemoryAllocator::GetMemoryRequirements(const VkImageCreateInfo& createInfo) const noexcept
{
	const VkDeviceImageMemoryRequirements query{.sType = VK_STRUCTURE_TYPE_DEVICE_IMAGE_MEMORY_REQUIREMENTS, .pCreateInfo = &createInfo};
	VkMemoryRequirements2 result{.sType = VK_STRUCTURE_TYPE_MEMORY_REQUIREMENTS_2};
	vkGetDeviceImageMemoryRequirements(m_device.GetNativeDevice(), &query, &result);
	return result.memoryRequirements;
}

VkMemoryRequirements VulkanGpuMemoryAllocator::GetMemoryRequirements(const VkBufferCreateInfo& createInfo) const noexcept
{
	const VkDeviceBufferMemoryRequirements query{.sType = VK_STRUCTURE_TYPE_DEVICE_BUFFER_MEMORY_REQUIREMENTS, .pCreateInfo = &createInfo};
	VkMemoryRequirements2 result{.sType = VK_STRUCTURE_TYPE_MEMORY_REQUIREMENTS_2};
	vkGetDeviceBufferMemoryRequirements(m_device.GetNativeDevice(), &query, &result);
	return result.memoryRequirements;
}

std::unique_ptr<VulkanGpuAllocationRecord> VulkanGpuMemoryAllocator::CreateBuffer(VkBufferCreateInfo createInfo, const VulkanMemoryRequest& request, std::wstring_view debugName) noexcept
{
	const auto queueFamilies = m_device.GetResourceQueueFamilies();
	createInfo.sharingMode = queueFamilies.size() > 1 ? VK_SHARING_MODE_CONCURRENT : VK_SHARING_MODE_EXCLUSIVE;
	createInfo.queueFamilyIndexCount = static_cast<std::uint32_t>(queueFamilies.size());
	createInfo.pQueueFamilyIndices = queueFamilies.data();

	VulkanRecordingResource native{.ResourceSizeInBytes = createInfo.size, .Usage = createInfo.usage, .ResourceKind = VulkanGpuAllocationResourceKind::Buffer};
	VmaAllocation allocation = nullptr;
	VkResult result = VK_ERROR_OUT_OF_DEVICE_MEMORY;
	if (request.MemoryBlock == nullptr)
	{
		const auto allocationInfo = ResolveAllocationCreateInfo(request.ResidencyClass);
		result = vmaCreateBufferWithAlignment(m_allocator, &createInfo, &allocationInfo, request.MinimumAlignment, &native.Buffer, &allocation, nullptr);
	}
	else if (EnsureBlockAllocated(*request.MemoryBlock, GetMemoryRequirements(createInfo)))
	{
		allocation = request.MemoryBlock->Allocation;
		result = vmaCreateAliasingBuffer2(m_allocator, allocation, request.MemoryBlockOffset, &createInfo, &native.Buffer);
	}
	if (!VulkanResult::Succeeded(result))
	{
		return {};
	}

	const bool bDeviceAddressRequested = (createInfo.usage & VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT) != 0;
	const auto getBufferAddress = m_device.GetRayTracingFunctions().GetBufferDeviceAddress;
	if (bDeviceAddressRequested && getBufferAddress)
	{
		const VkBufferDeviceAddressInfo addressInfo{.sType = VK_STRUCTURE_TYPE_BUFFER_DEVICE_ADDRESS_INFO, .buffer = native.Buffer};
		native.BufferDeviceAddress = getBufferAddress(m_device.GetNativeDevice(), &addressInfo);
	}
	return RegisterResource(native, allocation, request, debugName);
}

std::unique_ptr<VulkanGpuAllocationRecord> VulkanGpuMemoryAllocator::CreateImage(VkImageCreateInfo createInfo, const VulkanMemoryRequest& request, std::wstring_view debugName) noexcept
{
	const auto queueFamilies = m_device.GetResourceQueueFamilies();
	createInfo.sharingMode = queueFamilies.size() > 1 ? VK_SHARING_MODE_CONCURRENT : VK_SHARING_MODE_EXCLUSIVE;
	createInfo.queueFamilyIndexCount = static_cast<std::uint32_t>(queueFamilies.size());
	createInfo.pQueueFamilyIndices = queueFamilies.data();

	VulkanRecordingResource native{
		.Format = createInfo.format,
		.Extent = createInfo.extent,
		.AspectMask = ResolveImageAspectMask(createInfo.format),
		.Usage = createInfo.usage,
		.ResourceKind = VulkanGpuAllocationResourceKind::Image
	};
	VmaAllocation allocation = nullptr;
	VkResult result = VK_ERROR_OUT_OF_DEVICE_MEMORY;
	if (request.MemoryBlock == nullptr)
	{
		const auto allocationInfo = ResolveAllocationCreateInfo(request.ResidencyClass);
		result = vmaCreateImage(m_allocator, &createInfo, &allocationInfo, &native.Image, &allocation, nullptr);
	}
	else if (EnsureBlockAllocated(*request.MemoryBlock, GetMemoryRequirements(createInfo)))
	{
		allocation = request.MemoryBlock->Allocation;
		result = vmaCreateAliasingImage2(m_allocator, allocation, request.MemoryBlockOffset, &createInfo, &native.Image);
	}
	if (!VulkanResult::Succeeded(result))
	{
		return {};
	}

	auto record = RegisterResource(native, allocation, request, debugName);
	record->ImageFlags = createInfo.flags;
	return record;
}

std::unique_ptr<VulkanGpuMemoryBlockRecord> VulkanGpuMemoryAllocator::CreateTransientMemoryBlock(std::uint64_t sizeInBytes, std::uint64_t alignment, std::wstring_view debugName) noexcept
{
	m_owner.AssertAccess();
	auto record = std::make_unique<VulkanGpuMemoryBlockRecord>();
	record->Allocator = m_allocator;
	record->SizeInBytes = sizeInBytes;
	record->Alignment = alignment;
	record->DebugName = Strings::ToNarrow(debugName);
	return record;
}

bool VulkanGpuMemoryAllocator::EnsureBlockAllocated(VulkanGpuMemoryBlockRecord& memoryBlock, VkMemoryRequirements requirements) noexcept
{
	if (memoryBlock.Allocation != nullptr)
	{
		return true;
	}

	// The first aliased resource supplies the memory types that the block must satisfy.
	requirements.size = std::max(requirements.size, memoryBlock.SizeInBytes);
	requirements.alignment = std::max(requirements.alignment, memoryBlock.Alignment);
	const VmaAllocationCreateInfo allocationCreateInfo{.flags = VMA_ALLOCATION_CREATE_CAN_ALIAS_BIT, .preferredFlags = VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT};
	const VkResult result = vmaAllocateMemory(m_allocator, &requirements, &allocationCreateInfo, &memoryBlock.Allocation, nullptr);
	if (!VulkanResult::Succeeded(result))
	{
		return false;
	}
	vmaSetAllocationName(m_allocator, memoryBlock.Allocation, memoryBlock.DebugName.c_str());
	return true;
}

static bool ContainsMappedRange(const VulkanGpuAllocationRecord& record, std::size_t offsetInBytes, std::size_t sizeInBytes) noexcept
{
	const bool bOffsetValid = offsetInBytes <= record.Native.ResourceSizeInBytes;
	const bool bRangeValid = bOffsetValid && sizeInBytes <= record.Native.ResourceSizeInBytes - offsetInBytes;
	return record.CpuMappedAddress != nullptr && bRangeValid;
}

bool VulkanGpuMemoryAllocator::WriteAllocation(VulkanGpuAllocationRecord& record, const void* data, std::size_t sizeInBytes, std::size_t destinationOffsetInBytes) noexcept
{
	const bool bSourceValid = data != nullptr && sizeInBytes != 0;
	if (!bSourceValid || !ContainsMappedRange(record, destinationOffsetInBytes, sizeInBytes))
	{
		return false;
	}

	std::memcpy(static_cast<std::byte*>(record.CpuMappedAddress) + destinationOffsetInBytes, data, sizeInBytes);
	return VulkanResult::Succeeded(vmaFlushAllocation(m_allocator, record.Allocation, destinationOffsetInBytes, sizeInBytes));
}

bool VulkanGpuMemoryAllocator::ReadAllocation(const VulkanGpuAllocationRecord& record, void* data, std::size_t sizeInBytes) noexcept
{
	const bool bReadable = ContainsMappedRange(record, 0, sizeInBytes);
	if (!bReadable || !VulkanResult::Succeeded(vmaInvalidateAllocation(m_allocator, record.Allocation, 0, sizeInBytes)))
	{
		return false;
	}

	std::memcpy(data, record.CpuMappedAddress, sizeInBytes);
	return true;
}

void VulkanGpuMemoryAllocator::PublishRecordingReadView() noexcept
{
	m_owner.AssertAccess();
	std::scoped_lock lock(m_recordsMutex);
	auto readView = std::make_shared<RecordingReadView>(m_liveRecords.size());
	readView->Records.reserve(m_liveRecords.size());
	for (VulkanGpuAllocationRecord* record : m_liveRecords)
	{
		if (record->IsExposed())
		{
			readView->Resources.Add(GetVulkanResourceHandle(*record), record->RecordingLifetime, readView->Records.size());
			readView->Records.push_back(record);
		}
	}
	readView->Resources.SortByHandle();
	m_recordingResources.store(std::move(readView), std::memory_order_release);
}

bool VulkanGpuMemoryAllocator::ResolveRecordingResource(RhiResourceHandle resource, bool bCoordinatorRecording, VulkanRecordingResource& outResource) const noexcept
{
	const auto readView = m_recordingResources.load(std::memory_order_acquire);
	const auto* entry = readView ? readView->Resources.Find(resource) : nullptr;
	const auto* record = entry ? readView->Records[entry->ResourceIndex] : nullptr;
	if (record == nullptr && bCoordinatorRecording)
	{
		record = FindAllocationRecord(resource);
	}
	if (record == nullptr)
	{
		return false;
	}
	outResource = record->Native;
	return true;
}

RhiRecordingResourceLifetime* VulkanGpuMemoryAllocator::RetainRecordingResource(RhiResourceHandle resource, bool bCoordinatorRecording) const noexcept
{
	const auto readView = m_recordingResources.load(std::memory_order_acquire);
	const auto* entry = readView ? readView->Resources.Find(resource) : nullptr;
	if (entry != nullptr || !bCoordinatorRecording)
	{
		return entry != nullptr ? entry->Lifetime->Retain() : nullptr;
	}
	auto* const record = FindAllocationRecord(resource);
	return record != nullptr ? record->RecordingLifetime.Retain() : nullptr;
}

VulkanGpuAllocationRecord* VulkanGpuMemoryAllocator::FindAllocationRecord(RhiResourceHandle resource) const noexcept
{
	m_owner.AssertAccess();
	std::scoped_lock lock(m_recordsMutex);
	const auto record = std::ranges::find_if(m_liveRecords, [resource](const auto* candidate) { return candidate->IsExposed() && GetVulkanResourceHandle(*candidate).Value == resource.Value; });
	return record != m_liveRecords.end() ? *record : nullptr;
}

void VulkanGpuMemoryAllocator::QueueDestroyResource(std::unique_ptr<VulkanGpuAllocationRecord> record) noexcept
{
	m_owner.AssertAccess();
	if (record != nullptr)
	{
		record->bPendingRelease = true;
		m_pendingReleases.push_back(std::move(record));
	}
}

void VulkanGpuMemoryAllocator::QueueDestroyMemoryBlock(std::unique_ptr<VulkanGpuMemoryBlockRecord> record) noexcept
{
	m_owner.AssertAccess();
	if (record != nullptr)
	{
		m_pendingMemoryBlockReleases.push_back(std::move(record));
	}
}

void VulkanGpuMemoryAllocator::DrainCompletedReleases(const std::array<std::uint64_t, RhiQueueTypeCount>& completedValues) noexcept
{
	m_owner.AssertAccess();
	std::erase_if(m_pendingReleases, [&completedValues](const auto& record) { return record->RecordingLifetime.CanRetire(completedValues); });
	// Destroy released aliases before checking whether their native blocks are empty.
	std::erase_if(m_pendingMemoryBlockReleases, [&completedValues](const auto& block) { return block->AliasingResourceCount == 0 && block->RecordingLifetime.CanRetire(completedValues); });
}

void VulkanGpuMemoryAllocator::FlushPendingReleases() noexcept
{
	std::array<std::uint64_t, RhiQueueTypeCount> completedValues{};
	completedValues.fill(UINT64_MAX);
	DrainCompletedReleases(completedValues);
}

std::unique_ptr<VulkanGpuAllocationRecord> VulkanGpuMemoryAllocator::RegisterResource(
	const VulkanRecordingResource& native,
	VmaAllocation allocation,
	const VulkanMemoryRequest& request,
	std::wstring_view debugName) noexcept
{
	if (!request.bRecordingSlotOwned)
	{
		m_owner.AssertAccess();
	}
	auto record = std::make_unique<VulkanGpuAllocationRecord>();
	record->Native = native;
	record->Allocation = allocation;
	record->ParentMemoryBlock = request.MemoryBlock;
	record->bRecordingSlotOwned = request.bRecordingSlotOwned;
	record->Owner = this;

	const std::string name = Strings::ToNarrow(debugName);
	if (request.MemoryBlock != nullptr)
	{
		record->RecordingLifetime.SetParent(request.MemoryBlock->RecordingLifetime);
		++request.MemoryBlock->AliasingResourceCount;
	}
	else
	{
		VmaAllocationInfo allocationInfo{};
		vmaGetAllocationInfo(m_allocator, allocation, &allocationInfo);
		record->CpuMappedAddress = allocationInfo.pMappedData;
		vmaSetAllocationName(m_allocator, allocation, name.c_str());
	}
	const bool bBuffer = native.ResourceKind == VulkanGpuAllocationResourceKind::Buffer;
	m_device.SetObjectName(bBuffer ? VK_OBJECT_TYPE_BUFFER : VK_OBJECT_TYPE_IMAGE, GetVulkanResourceHandle(*record).Value, name);

	std::scoped_lock lock(m_recordsMutex);
	m_liveRecords.push_back(record.get());
	return record;
}

void VulkanGpuMemoryAllocator::DestroyAllocation(VulkanGpuAllocationRecord& record) noexcept
{
	if (!record.bRecordingSlotOwned)
	{
		m_owner.AssertAccess();
	}
	{
		std::scoped_lock lock(m_recordsMutex);
		std::erase(m_liveRecords, &record);
	}

	const auto& native = record.Native;
	if (native.AccelerationStructure != VK_NULL_HANDLE)
	{
		m_device.GetRayTracingFunctions().DestroyAccelerationStructure(m_device.GetNativeDevice(), native.AccelerationStructure, nullptr);
	}

	// The memory block owns the allocation of an aliased resource.
	const VmaAllocation allocation = record.ParentMemoryBlock == nullptr ? record.Allocation : nullptr;
	if (native.ResourceKind == VulkanGpuAllocationResourceKind::Buffer)
	{
		vmaDestroyBuffer(m_allocator, native.Buffer, allocation);
	}
	else
	{
		vmaDestroyImage(m_allocator, native.Image, allocation);
	}
}
