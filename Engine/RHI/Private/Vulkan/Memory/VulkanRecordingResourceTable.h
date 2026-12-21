#pragma once

#include "Resources/RhiResourceDesc.h"
#include "Resources/RhiResourceHandles.h"
#include "Vulkan/Memory/VulkanRecordingResource.h"

#include <atomic>
#include <memory>
#include <span>

class RhiRecordingResourceLifetime;
struct VulkanGpuAllocationRecord;

class VulkanRecordingResourceTable final
{
public:
	VulkanRecordingResourceTable() noexcept;
	~VulkanRecordingResourceTable() noexcept;

	VulkanRecordingResourceTable(const VulkanRecordingResourceTable&) = delete;
	VulkanRecordingResourceTable& operator=(const VulkanRecordingResourceTable&) = delete;
	VulkanRecordingResourceTable(VulkanRecordingResourceTable&&) = delete;
	VulkanRecordingResourceTable& operator=(VulkanRecordingResourceTable&&) = delete;

private:
	friend class VulkanGpuMemoryAllocator;

	void Publish(std::span<VulkanGpuAllocationRecord* const> records) noexcept;
	bool Resolve(RhiResourceHandle resource, VulkanRecordingResource& outResource) const noexcept;
	bool Resolve(RhiGpuVirtualAddress address, VulkanRecordingResource& outResource) const noexcept;
	RhiRecordingResourceLifetime* Retain(RhiResourceHandle resource) const noexcept;

	struct AddressEntry;
	struct ReadView;

	static std::shared_ptr<ReadView> BuildReadView(std::span<VulkanGpuAllocationRecord* const> records);
	static const VulkanGpuAllocationRecord* FindExactAddress(const ReadView& readView, RhiGpuVirtualAddress address) noexcept;
	static const VulkanGpuAllocationRecord* FindBufferAddress(const ReadView& readView, RhiGpuVirtualAddress address) noexcept;

	std::atomic<std::shared_ptr<const ReadView>> m_readView;
};
