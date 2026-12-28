// Allocates Vulkan buffers and images through VMA with the usage each kind requires.

#include "Vulkan/Memory/VulkanGpuMemoryAllocator.h"

#include "Core/Public/Strings/StringUtils.h"
#include "Vulkan/Commands/VulkanCommandQueue.h"
#include "Vulkan/Device/VulkanDevice.h"
#include "Vulkan/Diagnostics/VulkanResult.h"

#include <vk_mem_alloc.h>

#include <string>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_vulkanMemoryLogger, "RHI.Vulkan.Memory");

static VmaAllocationCreateInfo ResolveAllocationCreateInfo(RhiMemoryResidencyClass residencyClass) noexcept
{
	switch (residencyClass)
	{
		case RhiMemoryResidencyClass::DeviceLocalDedicated:
			return {.flags = VMA_ALLOCATION_CREATE_DEDICATED_MEMORY_BIT, .usage = VMA_MEMORY_USAGE_AUTO_PREFER_DEVICE};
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
	GpuMemoryAllocator(device.GetCommandQueues()),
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
		.vulkanApiVersion = VK_API_VERSION_1_3};

	const VkResult result = vmaCreateAllocator(&allocatorCreateInfo, &m_allocator);
	VulkanResult::RequireSuccess(result, "vmaCreateAllocator", g_vulkanMemoryLogger);
}

VulkanGpuMemoryAllocator::~VulkanGpuMemoryAllocator() noexcept
{
	DestroyPendingRecords();
	vmaDestroyAllocator(m_allocator);
}

void VulkanGpuMemoryAllocator::SetCurrentFrameIndex(std::uint32_t frameIndex) noexcept
{
	AssertOwner();
	vmaSetCurrentFrameIndex(m_allocator, frameIndex);
}

std::unique_ptr<VulkanGpuAllocationRecord> VulkanGpuMemoryAllocator::CreateBuffer(VkBufferCreateInfo createInfo, const VulkanMemoryRequest& request, std::wstring_view debugName) noexcept
{
	const auto queueFamilies = m_device.GetResourceQueueFamilies();
	createInfo.sharingMode = queueFamilies.size() > 1 ? VK_SHARING_MODE_CONCURRENT : VK_SHARING_MODE_EXCLUSIVE;
	createInfo.queueFamilyIndexCount = static_cast<std::uint32_t>(queueFamilies.size());
	createInfo.pQueueFamilyIndices = queueFamilies.data();

	VulkanRecordingResource native{.ResourceSizeInBytes = createInfo.size, .Usage = createInfo.usage, .ResourceKind = VulkanGpuAllocationResourceKind::Buffer};
	VmaAllocation allocation = nullptr;
	const auto allocationInfo = ResolveAllocationCreateInfo(request.ResidencyClass);
	const VkResult result = vmaCreateBufferWithAlignment(m_allocator, &createInfo, &allocationInfo, request.MinimumAlignment, &native.Buffer, &allocation, nullptr);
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
	return RegisterResource(native, allocation, request.bRecordingSlotOwned, debugName);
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
		.ResourceKind = VulkanGpuAllocationResourceKind::Image};
	VmaAllocation allocation = nullptr;
	const auto allocationInfo = ResolveAllocationCreateInfo(request.ResidencyClass);
	const VkResult result = vmaCreateImage(m_allocator, &createInfo, &allocationInfo, &native.Image, &allocation, nullptr);
	if (!VulkanResult::Succeeded(result))
	{
		return {};
	}

	auto record = RegisterResource(native, allocation, request.bRecordingSlotOwned, debugName);
	record->ImageFlags = createInfo.flags;
	return record;
}

std::unique_ptr<GpuAllocationRecord> VulkanGpuMemoryAllocator::RegisterExternalImage(const VulkanRecordingResource& native, std::wstring_view debugName) noexcept
{
	auto record = std::make_unique<VulkanGpuAllocationRecord>();
	record->Native = native;
	record->bExternalImage = true;
	const std::string name = Strings::ToNarrow(debugName);
	m_device.SetObjectName(VK_OBJECT_TYPE_IMAGE, native.Image, name);
	RegisterRecord(*record, RhiResourceHandle{native.Image});
	return record;
}

std::unique_ptr<GpuAllocationRecord> VulkanGpuMemoryAllocator::CreateHostBuffer(GpuHostBufferKind kind, std::uint64_t sizeInBytes, std::wstring_view debugName) noexcept
{
	VkBufferCreateInfo createInfo{.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO, .size = sizeInBytes};
	VulkanMemoryRequest request{.ResidencyClass = RhiMemoryResidencyClass::HostUpload};
	switch (kind)
	{
		case GpuHostBufferKind::Staging:
			createInfo.usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT;
			break;
		case GpuHostBufferKind::Readback:
			createInfo.usage = VK_BUFFER_USAGE_TRANSFER_DST_BIT;
			request.ResidencyClass = RhiMemoryResidencyClass::HostReadback;
			break;
		case GpuHostBufferKind::RecordingUpload:
			createInfo.usage = VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT | VK_BUFFER_USAGE_STORAGE_BUFFER_BIT;
			request.bRecordingSlotOwned = true;
			break;
		case GpuHostBufferKind::ShaderTable:
			createInfo.usage = VK_BUFFER_USAGE_SHADER_BINDING_TABLE_BIT_KHR | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT;
			request.MinimumAlignment = m_device.GetRayTracingCapabilities().ShaderTableAlignmentInBytes;
			break;
	}
	return CreateBuffer(createInfo, request, debugName);
}

RhiGpuVirtualAddress VulkanGpuMemoryAllocator::GetBufferAddress(const GpuAllocationRecord& buffer) const noexcept
{
	return static_cast<const VulkanGpuAllocationRecord&>(buffer).Native.BufferDeviceAddress;
}

bool VulkanGpuMemoryAllocator::FlushMappedRange(const GpuAllocationRecord& buffer, std::uint64_t offsetInBytes, std::uint64_t sizeInBytes) noexcept
{
	const VmaAllocation allocation = static_cast<const VulkanGpuAllocationRecord&>(buffer).Allocation;
	return VulkanResult::Succeeded(vmaFlushAllocation(m_allocator, allocation, offsetInBytes, sizeInBytes));
}

bool VulkanGpuMemoryAllocator::InvalidateMappedRange(const GpuAllocationRecord& buffer) noexcept
{
	const VmaAllocation allocation = static_cast<const VulkanGpuAllocationRecord&>(buffer).Allocation;
	return VulkanResult::Succeeded(vmaInvalidateAllocation(m_allocator, allocation, 0, VK_WHOLE_SIZE));
}

VulkanGpuAllocationRecord* VulkanGpuMemoryAllocator::FindAllocationRecord(RhiResourceHandle resource) const noexcept
{
	return static_cast<VulkanGpuAllocationRecord*>(FindLiveRecord(resource));
}

bool VulkanGpuMemoryAllocator::ResolveRecordingResource(RhiResourceHandle resource, bool bCoordinatorRecording, VulkanRecordingResource& outResource) const noexcept
{
	GpuAllocationRecord* const record = RetainRecordingRecord(resource, bCoordinatorRecording);
	if (record == nullptr)
	{
		return false;
	}
	outResource = static_cast<const VulkanGpuAllocationRecord*>(record)->Native;
	record->RecordingLifetime.Release();
	return true;
}

std::unique_ptr<VulkanGpuAllocationRecord> VulkanGpuMemoryAllocator::RegisterResource(
	const VulkanRecordingResource& native,
	VmaAllocation allocation,
	bool bRecordingSlotOwned,
	std::wstring_view debugName) noexcept
{
	auto record = std::make_unique<VulkanGpuAllocationRecord>();
	record->Native = native;
	record->Allocation = allocation;
	record->bRecordingSlotOwned = bRecordingSlotOwned;
	VmaAllocationInfo allocationInfo{};
	vmaGetAllocationInfo(m_allocator, allocation, &allocationInfo);
	if (allocationInfo.pMappedData != nullptr)
	{
		record->CpuMemory = {static_cast<std::byte*>(allocationInfo.pMappedData), native.ResourceSizeInBytes};
	}

	const std::string name = Strings::ToNarrow(debugName);
	vmaSetAllocationName(m_allocator, allocation, name.c_str());
	const bool bBuffer = native.ResourceKind == VulkanGpuAllocationResourceKind::Buffer;
	const RhiResourceHandle handle = bBuffer ? RhiResourceHandle{native.Buffer} : RhiResourceHandle{native.Image};
	m_device.SetObjectName(bBuffer ? VK_OBJECT_TYPE_BUFFER : VK_OBJECT_TYPE_IMAGE, handle.Value, name);
	RegisterRecord(*record, handle);
	return record;
}

void VulkanGpuMemoryAllocator::DestroyResource(VulkanGpuAllocationRecord& record) noexcept
{
	const VulkanRecordingResource& native = record.Native;
	if (native.AccelerationStructure != VK_NULL_HANDLE)
	{
		m_device.GetRayTracingFunctions().DestroyAccelerationStructure(m_device.GetNativeDevice(), native.AccelerationStructure, nullptr);
	}

	if (native.ResourceKind == VulkanGpuAllocationResourceKind::Buffer)
	{
		vmaDestroyBuffer(m_allocator, native.Buffer, record.Allocation);
	}
	else if (!record.bExternalImage)
	{
		vmaDestroyImage(m_allocator, native.Image, record.Allocation);
	}
}
