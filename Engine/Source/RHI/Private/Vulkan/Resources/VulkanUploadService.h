#pragma once

#include "RHI/Public/Resources/RhiUploadService.h"

#include <cstddef>
#include <cstdint>
#include <memory>
#include <span>

class VulkanGpuMemoryAllocator;
class VulkanRhiCommandList;
struct VulkanGpuAllocationRecord;

class VulkanUploadService final : public RhiUploadService
{
public:
	explicit VulkanUploadService(VulkanGpuMemoryAllocator& memoryAllocator);
	~VulkanUploadService() noexcept;

	VulkanUploadService(const VulkanUploadService&) = delete;
	VulkanUploadService& operator=(const VulkanUploadService&) = delete;
	VulkanUploadService(VulkanUploadService&&) = delete;
	VulkanUploadService& operator=(VulkanUploadService&&) = delete;

	bool UploadBuffer(RhiCommandList& commandList, RhiOwnedResourceHandle destination, std::span<const std::byte> data, ResourceState finalState, std::wstring_view debugName) override;
	bool UploadTexture(RhiCommandList& commandList, RhiOwnedResourceHandle destination, const RhiTextureUploadDesc& textureUpload, ResourceState finalState, std::wstring_view debugName) override;

private:
	std::unique_ptr<VulkanGpuAllocationRecord> CreateStagingBuffer(VkDeviceSize size, std::wstring_view debugName);
	void RetireStaging(VulkanRhiCommandList& commandList, const VulkanGpuAllocationRecord& destination, std::unique_ptr<VulkanGpuAllocationRecord> staging) noexcept;
	static void RecordBufferUpload(
		VulkanRhiCommandList& commandList,
		const VulkanGpuAllocationRecord& destination,
		const VulkanGpuAllocationRecord& stagingResource,
		std::uint64_t sizeInBytes,
		ResourceState finalState) noexcept;
	static void RecordTextureUpload(
		VulkanRhiCommandList& commandList,
		const VulkanGpuAllocationRecord& destination,
		const VulkanGpuAllocationRecord& stagingResource,
		const RhiTextureUploadDesc& textureUpload,
		std::span<const VkBufferImageCopy> copyRegions,
		ResourceState finalState) noexcept;

	VulkanGpuMemoryAllocator& m_memoryAllocator;
};
