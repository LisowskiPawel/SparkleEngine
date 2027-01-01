// Keeps the Vulkan views and the descriptor tables that recording threads write into their descriptor sets.

#pragma once

#include "RHI/Public/Descriptors/RhiDescriptorAllocator.h"
#include "RHI/Public/Interop/RhiNativeHandles.h"
#include "Vulkan/Descriptors/VulkanDescriptorWrites.h"
#include "Vulkan/VulkanIncludes.h"

#include <atomic>
#include <cstdint>
#include <memory>
#include <vector>

class VulkanDevice;
class VulkanGpuMemoryAllocator;

class VulkanDescriptorAllocator final : public RhiDescriptorAllocator
{
public:
	VulkanDescriptorAllocator(VulkanDevice& device, VulkanGpuMemoryAllocator& memoryAllocator, const RhiCapabilities& capabilities) noexcept;
	~VulkanDescriptorAllocator() noexcept override;

	RhiCpuDescriptorHandle GetResourceViewCpuHandle(RhiResourceViewHandle view) const noexcept override;
	RhiGpuDescriptorHandle GetResourceViewGpuHandle(RhiResourceViewHandle view) const noexcept override;
	VkImageView GetRegisteredImageView(RhiGpuDescriptorHandle descriptorHandle) const noexcept;

	// For recording threads: what the last snapshot holds; empty or null when it has nothing under the handle.
	VulkanDescriptorEntry ResolveRecordingDescriptor(RhiGpuDescriptorHandle handle) const noexcept;
	std::shared_ptr<const std::vector<VulkanDescriptorEntry>> ResolveRecordingTable(RhiDescriptorTableHandle handle) const noexcept;

private:
	struct ResourceViewRecord final
	{
		VkImage Image = VK_NULL_HANDLE;
		VkImageView ImageView = VK_NULL_HANDLE;
		RhiTextureViewRange Texture = {};
		VkImageAspectFlags AspectMask = 0;
		VulkanDescriptorEntry Descriptor;
	};

	struct RecordingDescriptor final
	{
		VulkanDescriptorEntry Entry;
		std::uint16_t Generation = 0;
	};

	struct RecordingTable final
	{
		std::shared_ptr<const std::vector<VulkanDescriptorEntry>> Entries;
		std::uint16_t Generation = 0;
	};

	struct RecordingSnapshot final
	{
		std::vector<RecordingDescriptor> Descriptors;
		std::vector<RecordingTable> Tables;
	};

	bool CreateNativeView(std::uint32_t slot, const RhiResourceViewDesc& desc) override;
	void DestroyNativeView(std::uint32_t slot) noexcept override;
	bool CreateNativeTable(std::uint32_t slot, std::span<const std::uint32_t> viewSlots) override;
	void DestroyNativeTable(std::uint32_t slot) noexcept override;

	void RefreshRecordingSnapshot() noexcept override;
	NativeTextureViewInfo ResolveNativeTextureViewInfo(RhiResourceViewHandle view, RhiResourceHandle resource, RhiResourceState state) const noexcept override;

	ResourceViewRecord CreateImageViewRecord(const RhiResourceViewDesc& desc) const;
	VkImageView CreateImageView(const RhiResourceViewDesc& desc, VkImageAspectFlags aspectMask) const;

	VulkanDevice& m_device;
	VulkanGpuMemoryAllocator& m_memoryAllocator;
	std::vector<ResourceViewRecord> m_resourceViews;
	std::vector<std::shared_ptr<const std::vector<VulkanDescriptorEntry>>> m_descriptorTables;
	std::atomic<std::shared_ptr<const RecordingSnapshot>> m_recordingSnapshot;
	bool m_bRecordingSnapshotStale = true;
};
