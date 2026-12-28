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
		{
			VmaAllocationCreateInfo allocationCreateInfo = {.flags = VMA_ALLOCATION_CREATE_DEDICATED_MEMORY_BIT, .usage = VMA_MEMORY_USAGE_AUTO_PREFER_DEVICE};
			return allocationCreateInfo;
		}

		case RhiMemoryResidencyClass::HostUpload:
		{
			VmaAllocationCreateInfo allocationCreateInfo = {
				.flags = VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT | VMA_ALLOCATION_CREATE_MAPPED_BIT,
				.usage = VMA_MEMORY_USAGE_AUTO_PREFER_HOST};
			return allocationCreateInfo;
		}

		case RhiMemoryResidencyClass::HostReadback:
		{
			VmaAllocationCreateInfo allocationCreateInfo = {.flags = VMA_ALLOCATION_CREATE_HOST_ACCESS_RANDOM_BIT | VMA_ALLOCATION_CREATE_MAPPED_BIT, .usage = VMA_MEMORY_USAGE_AUTO_PREFER_HOST};
			return allocationCreateInfo;
		}

		case RhiMemoryResidencyClass::DeviceLocal:
		default:
		{
			VmaAllocationCreateInfo allocationCreateInfo = {.usage = VMA_MEMORY_USAGE_AUTO_PREFER_DEVICE};
			return allocationCreateInfo;
		}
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
		{
			const auto imageAspectMask = VK_IMAGE_ASPECT_DEPTH_BIT | VK_IMAGE_ASPECT_STENCIL_BIT;
			return imageAspectMask;
		}

		default:
			return VK_IMAGE_ASPECT_COLOR_BIT;
	}
}

VulkanGpuMemoryAllocator::VulkanGpuMemoryAllocator(VulkanDevice& device) noexcept :
	GpuMemoryAllocator(device.GetCommandQueues()),
	m_device(device)
{
	VmaAllocatorCreateFlags allocatorFlags = m_device.GetFeatureStatus().bEnabledMemoryBudget ? VMA_ALLOCATOR_CREATE_EXT_MEMORY_BUDGET_BIT : 0;
	const bool bGetRayTracingCapabilities = static_cast<bool>(m_device.GetRayTracingCapabilities().bSupportsAccelerationStructure);
	if (bGetRayTracingCapabilities)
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

	VulkanRecordingResource native{.ResourceSizeInBytes = createInfo.size, .ResourceKind = VulkanGpuAllocationResourceKind::Buffer};
	VmaAllocation allocation = nullptr;
	const auto allocationInfo = ResolveAllocationCreateInfo(request.ResidencyClass);
	const VkResult result = vmaCreateBufferWithAlignment(m_allocator, &createInfo, &allocationInfo, request.MinimumAlignment, &native.Buffer, &allocation, nullptr);
	const bool bVulkanResultSucceeded = VulkanResult::Succeeded(result);
	if (!bVulkanResultSucceeded)
	{
		return {};
	}

	const bool bDeviceAddressRequested = (createInfo.usage & VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT) != 0;
	const auto getBufferAddress = m_device.GetRayTracingFunctions().GetBufferDeviceAddress;
	const bool bResolveAddress = bDeviceAddressRequested && getBufferAddress;
	if (bResolveAddress)
	{
		const VkBufferDeviceAddressInfo addressInfo{.sType = VK_STRUCTURE_TYPE_BUFFER_DEVICE_ADDRESS_INFO, .buffer = native.Buffer};
		const auto nativeDevice = m_device.GetNativeDevice();
		native.BufferDeviceAddress = getBufferAddress(nativeDevice, &addressInfo);
	}

	auto record = RegisterResource(native, allocation, request.bRecordingSlotOwned, debugName);
	record->Usage = createInfo.usage;
	return record;
}

std::unique_ptr<VulkanGpuAllocationRecord> VulkanGpuMemoryAllocator::CreateImage(VkImageCreateInfo createInfo, const VulkanMemoryRequest& request, std::wstring_view debugName) noexcept
{
	const auto queueFamilies = m_device.GetResourceQueueFamilies();
	createInfo.sharingMode = queueFamilies.size() > 1 ? VK_SHARING_MODE_CONCURRENT : VK_SHARING_MODE_EXCLUSIVE;
	createInfo.queueFamilyIndexCount = static_cast<std::uint32_t>(queueFamilies.size());
	createInfo.pQueueFamilyIndices = queueFamilies.data();

	VulkanRecordingResource native{.Extent = createInfo.extent, .AspectMask = ResolveImageAspectMask(createInfo.format), .ResourceKind = VulkanGpuAllocationResourceKind::Image};

	VmaAllocation allocation = nullptr;
	const auto allocationInfo = ResolveAllocationCreateInfo(request.ResidencyClass);
	const VkResult result = vmaCreateImage(m_allocator, &createInfo, &allocationInfo, &native.Image, &allocation, nullptr);
	const bool bVulkanResultSucceeded = VulkanResult::Succeeded(result);
	if (!bVulkanResultSucceeded)
	{
		return {};
	}

	auto record = RegisterResource(native, allocation, request.bRecordingSlotOwned, debugName);
	record->Usage = createInfo.usage;
	record->ImageFormat = createInfo.format;
	record->ImageFlags = createInfo.flags;
	return record;
}

std::unique_ptr<GpuAllocationRecord> VulkanGpuMemoryAllocator::RegisterSwapChainImage(VkImage image, const VkSwapchainCreateInfoKHR& swapChain) noexcept
{
	auto record = std::make_unique<VulkanGpuAllocationRecord>();
	record->Native = {
		.Image = image,
		.Extent = {.width = swapChain.imageExtent.width, .height = swapChain.imageExtent.height, .depth = 1},
		.AspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
		.ResourceKind = VulkanGpuAllocationResourceKind::Image};
	record->Usage = swapChain.imageUsage;
	record->ImageFormat = swapChain.imageFormat;
	record->bExternalImage = true;
	m_device.SetObjectName(VK_OBJECT_TYPE_IMAGE, image, "RHI_BackBuffer");
	RegisterRecord(*record, RhiResourceHandle{image});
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

	auto hostBuffer = CreateBuffer(createInfo, request, debugName);
	return hostBuffer;
}

RhiGpuVirtualAddress VulkanGpuMemoryAllocator::GetBufferAddress(const GpuAllocationRecord& buffer) const noexcept
{
	auto bufferAddress = static_cast<const VulkanGpuAllocationRecord&>(buffer).Native.BufferDeviceAddress;
	return bufferAddress;
}

bool VulkanGpuMemoryAllocator::FlushMappedRange(const GpuAllocationRecord& buffer, std::uint64_t offsetInBytes, std::uint64_t sizeInBytes) noexcept
{
	const VmaAllocation allocation = static_cast<const VulkanGpuAllocationRecord&>(buffer).Allocation;
	const auto result = vmaFlushAllocation(m_allocator, allocation, offsetInBytes, sizeInBytes);
	const bool bFlushMappedRange = VulkanResult::Succeeded(result);
	return bFlushMappedRange;
}

bool VulkanGpuMemoryAllocator::InvalidateMappedRange(const GpuAllocationRecord& buffer) noexcept
{
	const VmaAllocation allocation = static_cast<const VulkanGpuAllocationRecord&>(buffer).Allocation;
	const auto result = vmaInvalidateAllocation(m_allocator, allocation, 0, VK_WHOLE_SIZE);
	const bool bInvalidateMappedRange = VulkanResult::Succeeded(result);
	return bInvalidateMappedRange;
}

VulkanGpuAllocationRecord* VulkanGpuMemoryAllocator::FindAllocationRecord(RhiResourceHandle resource) const noexcept
{
	const auto record = FindLiveRecord(resource);
	auto allocationRecord = static_cast<VulkanGpuAllocationRecord*>(record);
	return allocationRecord;
}

bool VulkanGpuMemoryAllocator::ResolveRecordingResource(RhiResourceHandle resource, bool bCoordinatorRecording, VulkanRecordingResource& outResource) const noexcept
{
	GpuAllocationRecord* const record = RetainRecordingRecord(resource, bCoordinatorRecording);
	const bool bMissingRecord = record == nullptr;
	if (bMissingRecord)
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

	const bool bHasPMappedData = allocationInfo.pMappedData != nullptr;
	if (bHasPMappedData)
	{
		record->CpuMemory = {static_cast<std::byte*>(allocationInfo.pMappedData), native.ResourceSizeInBytes};
	}

	const std::string name = Strings::ToNarrow(debugName);
	auto* const nameText = name.c_str();
	vmaSetAllocationName(m_allocator, allocation, nameText);

	const bool bBuffer = native.ResourceKind == VulkanGpuAllocationResourceKind::Buffer;
	const RhiResourceHandle handle = bBuffer ? RhiResourceHandle{native.Buffer} : RhiResourceHandle{native.Image};
	m_device.SetObjectName(bBuffer ? VK_OBJECT_TYPE_BUFFER : VK_OBJECT_TYPE_IMAGE, handle.Value, name);
	RegisterRecord(*record, handle);
	return record;
}

void VulkanGpuMemoryAllocator::DestroyResource(VulkanGpuAllocationRecord& record) noexcept
{
	const VulkanRecordingResource& native = record.Native;
	const bool bHasAccelerationStructure = native.AccelerationStructure != VK_NULL_HANDLE;
	if (bHasAccelerationStructure)
	{
		const auto nativeDevice = m_device.GetNativeDevice();
		m_device.GetRayTracingFunctions().DestroyAccelerationStructure(nativeDevice, native.AccelerationStructure, nullptr);
	}

	const bool bIsBuffer = native.ResourceKind == VulkanGpuAllocationResourceKind::Buffer;
	if (bIsBuffer)
	{
		vmaDestroyBuffer(m_allocator, native.Buffer, record.Allocation);
	}
	else if (!record.bExternalImage)
	{
		vmaDestroyImage(m_allocator, native.Image, record.Allocation);
	}
}
