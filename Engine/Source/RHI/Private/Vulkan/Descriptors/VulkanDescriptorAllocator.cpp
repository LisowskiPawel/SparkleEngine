// Keeps the Vulkan views and the descriptor tables that recording threads write into their descriptor sets.

#include "Vulkan/Descriptors/VulkanDescriptorAllocator.h"

#include "Vulkan/Descriptors/VulkanDescriptorHandles.h"
#include "Vulkan/Device/VulkanDevice.h"
#include "Vulkan/Diagnostics/VulkanResult.h"
#include "Vulkan/Memory/VulkanGpuAllocation.h"
#include "Vulkan/Memory/VulkanGpuMemoryAllocator.h"
#include "Vulkan/VulkanTypeConversions.h"

#include <algorithm>
#include <utility>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_vulkanDescriptorAllocatorLogger, "RHI.Vulkan.DescriptorAllocator");

static VulkanDescriptorEntry DescribeImage(RhiResourceViewKind kind, VkImageView imageView) noexcept
{
	switch (kind)
	{
		case RhiResourceViewKind::TextureShaderResource:
		{
			VulkanDescriptorEntry describeImage = {.Type = VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, .Image = {.imageView = imageView, .imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL}};
			return describeImage;
		}

		case RhiResourceViewKind::TextureUnorderedAccess:
		{
			VulkanDescriptorEntry describeImage = {.Type = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, .Image = {.imageView = imageView, .imageLayout = VK_IMAGE_LAYOUT_GENERAL}};
			return describeImage;
		}

		default:
			// Attachments are bound by their view, not by a descriptor.
			return {};
	}
}

VulkanDescriptorAllocator::VulkanDescriptorAllocator(VulkanDevice& device, VulkanGpuMemoryAllocator& memoryAllocator, const RhiCapabilities& capabilities) noexcept :
	RhiDescriptorAllocator(capabilities),
	m_device(device),
	m_memoryAllocator(memoryAllocator)
{
}

VulkanDescriptorAllocator::~VulkanDescriptorAllocator() noexcept
{
	for (std::uint32_t slot = 0; slot < m_resourceViews.size(); ++slot)
	{
		DestroyNativeView(slot);
	}
}

bool VulkanDescriptorAllocator::CreateNativeView(std::uint32_t slot, const RhiResourceViewDesc& desc)
{
	ResourceViewRecord record;
	const bool bBufferView = desc.Kind == RhiResourceViewKind::BufferShaderResource || desc.Kind == RhiResourceViewKind::BufferUnorderedAccess;
	if (bBufferView)
	{
		const auto buffer = static_cast<VkBuffer>(desc.Resource.Value);
		record.Descriptor = {.Type = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, .Buffer = {.buffer = buffer, .offset = desc.Buffer.OffsetInBytes, .range = desc.Buffer.SizeInBytes}};
	}
	else
	{
		record = CreateImageViewRecord(desc);
	}

	const auto resourceViewCount = m_resourceViews.size();
	const auto viewCount = std::max<std::size_t>(resourceViewCount, slot + 1u);
	m_resourceViews.resize(viewCount);
	m_resourceViews[slot] = record;
	m_bRecordingSnapshotStale = true;

	return true;
}

VulkanDescriptorAllocator::ResourceViewRecord VulkanDescriptorAllocator::CreateImageViewRecord(const RhiResourceViewDesc& desc) const
{
	const VkImageAspectFlags aspectMask = VulkanTypeConversions::ResolveAspectMask(desc.Format);
	const VkImageView imageView = CreateImageView(desc, aspectMask);
	VulkanDescriptorAllocator::ResourceViewRecord imageViewRecord =
		{.Image = static_cast<VkImage>(desc.Resource.Value), .ImageView = imageView, .Texture = desc.Texture, .AspectMask = aspectMask, .Descriptor = DescribeImage(desc.Kind, imageView)};
	return imageViewRecord;
}

VkImageView VulkanDescriptorAllocator::CreateImageView(const RhiResourceViewDesc& desc, VkImageAspectFlags aspectMask) const
{
	const VkImageViewType flatViewType = desc.Texture.ArraySize > 1 ? VK_IMAGE_VIEW_TYPE_2D_ARRAY : VK_IMAGE_VIEW_TYPE_2D;

	const VkImageViewCreateInfo createInfo{
		.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
		.image = static_cast<VkImage>(desc.Resource.Value),
		.viewType = desc.TextureDimension == RhiTextureDimension::TextureCube ? VK_IMAGE_VIEW_TYPE_CUBE : flatViewType,
		.format = VulkanTypeConversions::ToVkFormat(desc.Format),
		.subresourceRange = VkImageSubresourceRange{
			.aspectMask = aspectMask,
			.baseMipLevel = desc.Texture.MostDetailedMip,
			.levelCount = desc.Texture.MipCount,
			.baseArrayLayer = desc.Texture.FirstArraySlice,
			.layerCount = desc.Texture.ArraySize}};

	VkImageView imageView = VK_NULL_HANDLE;
	const auto nativeDevice = m_device.GetNativeDevice();
	const VkResult result = vkCreateImageView(nativeDevice, &createInfo, nullptr, &imageView);
	VulkanResult::RequireSuccess(result, "vkCreateImageView", g_vulkanDescriptorAllocatorLogger);
	return imageView;
}

void VulkanDescriptorAllocator::DestroyNativeView(std::uint32_t slot) noexcept
{
	const auto nativeDevice = m_device.GetNativeDevice();
	vkDestroyImageView(nativeDevice, m_resourceViews[slot].ImageView, nullptr);
	m_resourceViews[slot] = {};
	m_bRecordingSnapshotStale = true;
}

bool VulkanDescriptorAllocator::CreateNativeTable(std::uint32_t slot, std::span<const std::uint32_t> viewSlots)
{
	std::vector<VulkanDescriptorEntry> entries;
	const auto viewSlotCount = viewSlots.size();
	entries.reserve(viewSlotCount);
	for (const std::uint32_t viewSlot : viewSlots)
	{
		const VulkanDescriptorEntry& entry = m_resourceViews[viewSlot].Descriptor;
		const bool bTypeMatches = entry.Type == VK_DESCRIPTOR_TYPE_MAX_ENUM;
		if (bTypeMatches)
		{
			return false;
		}

		entries.push_back(entry);
	}

	const auto descriptorTableCount = m_descriptorTables.size();
	const auto tableCount = std::max<std::size_t>(descriptorTableCount, slot + 1u);
	m_descriptorTables.resize(tableCount);
	m_descriptorTables[slot] = std::make_shared<const std::vector<VulkanDescriptorEntry>>(std::move(entries));
	m_bRecordingSnapshotStale = true;

	return true;
}

void VulkanDescriptorAllocator::DestroyNativeTable(std::uint32_t slot) noexcept
{
	m_descriptorTables[slot].reset();
	m_bRecordingSnapshotStale = true;
}

void VulkanDescriptorAllocator::RefreshRecordingSnapshot() noexcept
{
	const bool bExchange = static_cast<bool>(std::exchange(m_bRecordingSnapshotStale, false));
	if (!bExchange)
	{
		return;
	}

	auto snapshot = std::make_shared<RecordingSnapshot>();
	const auto resourceViewCount = m_resourceViews.size();
	snapshot->Descriptors.reserve(resourceViewCount);
	for (std::uint32_t slot = 0; slot < m_resourceViews.size(); ++slot)
	{
		snapshot->Descriptors.push_back({.Entry = m_resourceViews[slot].Descriptor, .Generation = m_resourceViewSlots.GetGeneration(slot)});
	}

	const auto descriptorTableCount = m_descriptorTables.size();
	snapshot->Tables.reserve(descriptorTableCount);
	for (std::uint32_t slot = 0; slot < m_descriptorTables.size(); ++slot)
	{
		snapshot->Tables.push_back({.Entries = m_descriptorTables[slot], .Generation = m_descriptorTableSlots.GetGeneration(slot)});
	}

	m_recordingSnapshot.store(std::move(snapshot), std::memory_order_release);
}

VulkanDescriptorEntry VulkanDescriptorAllocator::ResolveRecordingDescriptor(RhiGpuDescriptorHandle handle) const noexcept
{
	const RhiResourceViewHandle view = VulkanDescriptorHandles::DecodeGpuDescriptorHandle(handle);
	const std::shared_ptr<const RecordingSnapshot> snapshot = m_recordingSnapshot.load(std::memory_order_acquire);
	std::uint32_t slot = 0;
	std::uint16_t generation = 0;
	const bool bDecoded = snapshot != nullptr && RhiDescriptorSlots::Decode(view.Value, slot, generation);
	const bool bInSnapshot = bDecoded && slot < snapshot->Descriptors.size();
	const auto recordingDescriptor = bInSnapshot && snapshot->Descriptors[slot].Generation == generation ? snapshot->Descriptors[slot].Entry : VulkanDescriptorEntry{};
	return recordingDescriptor;
}

std::shared_ptr<const std::vector<VulkanDescriptorEntry>> VulkanDescriptorAllocator::ResolveRecordingTable(RhiDescriptorTableHandle handle) const noexcept
{
	const std::shared_ptr<const RecordingSnapshot> snapshot = m_recordingSnapshot.load(std::memory_order_acquire);
	std::uint32_t slot = 0;
	std::uint16_t generation = 0;
	const bool bDecoded = snapshot != nullptr && RhiDescriptorSlots::Decode(handle.Value, slot, generation);
	const bool bInSnapshot = bDecoded && slot < snapshot->Tables.size();
	const auto recordingTable = bInSnapshot && snapshot->Tables[slot].Generation == generation ? snapshot->Tables[slot].Entries : nullptr;
	return recordingTable;
}

RhiCpuDescriptorHandle VulkanDescriptorAllocator::GetResourceViewCpuHandle(RhiResourceViewHandle view) const noexcept
{
	const std::uint32_t slot = m_resourceViewSlots.Find(view.Value);
	const auto resourceViewCpuHandle = slot != RhiDescriptorSlots::InvalidIndex ? VulkanDescriptorHandles::MakeImageViewCpuHandle(m_resourceViews[slot].ImageView) : RhiCpuDescriptorHandle{};
	return resourceViewCpuHandle;
}

RhiGpuDescriptorHandle VulkanDescriptorAllocator::GetResourceViewGpuHandle(RhiResourceViewHandle view) const noexcept
{
	const std::uint32_t slot = m_resourceViewSlots.Find(view.Value);
	const bool bShaderVisible = slot != RhiDescriptorSlots::InvalidIndex && m_resourceViews[slot].Descriptor.Type != VK_DESCRIPTOR_TYPE_MAX_ENUM;
	const auto resourceViewGpuHandle = bShaderVisible ? VulkanDescriptorHandles::MakeGpuDescriptorHandle(view) : RhiGpuDescriptorHandle{};
	return resourceViewGpuHandle;
}

VkImageView VulkanDescriptorAllocator::GetRegisteredImageView(RhiGpuDescriptorHandle descriptorHandle) const noexcept
{
	const RhiResourceViewHandle view = VulkanDescriptorHandles::DecodeGpuDescriptorHandle(descriptorHandle);
	const std::uint32_t slot = m_resourceViewSlots.Find(view.Value);
	const auto registeredImageView = slot != RhiDescriptorSlots::InvalidIndex ? m_resourceViews[slot].ImageView : VK_NULL_HANDLE;
	return registeredImageView;
}

NativeTextureViewInfo VulkanDescriptorAllocator::ResolveNativeTextureViewInfo(RhiResourceViewHandle view, RhiResourceHandle resource, RhiResourceState state) const noexcept
{
	const std::uint32_t slot = m_resourceViewSlots.Find(view.Value);
	const VulkanGpuAllocationRecord* const allocation = m_memoryAllocator.FindAllocationRecord(resource);
	const bool bInvalidSlot = slot == RhiDescriptorSlots::InvalidIndex || allocation == nullptr;
	if (bInvalidSlot)
	{
		return {};
	}

	const ResourceViewRecord& record = m_resourceViews[slot];
	const VulkanRecordingResource& native = allocation->Native;
	const VulkanResourceStateMapping stateMapping = VulkanTypeConversions::ToResourceStateMapping(state);
	auto nativeTextureViewInfo = NativeTextureViewInfo{
		.Resource = NativeResourceHandle{record.Image},
		.View = NativeTextureViewHandle{record.ImageView},
		.NativeState = static_cast<std::uint32_t>(stateMapping.ImageLayout),
		.NativeFormat = static_cast<std::uint32_t>(allocation->ImageFormat),
		.Width = native.Extent.width,
		.Height = native.Extent.height,
		.MipLevels = record.Texture.MipCount,
		.ArrayLayers = record.Texture.ArraySize,
		.SubresourceAspectMask = static_cast<std::uint32_t>(record.AspectMask),
		.SubresourceBaseMipLevel = record.Texture.MostDetailedMip,
		.SubresourceLevelCount = record.Texture.MipCount,
		.SubresourceBaseArrayLayer = record.Texture.FirstArraySlice,
		.SubresourceLayerCount = record.Texture.ArraySize,
		.NativeFlags = static_cast<std::uint32_t>(allocation->ImageFlags),
		.NativeUsage = static_cast<std::uint32_t>(allocation->Usage)};
	return nativeTextureViewInfo;
}
