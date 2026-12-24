#pragma once

#include "RHI/Public/Descriptors/RhiDescriptorHandles.h"
#include "Descriptors/RhiDescriptorSlots.h"
#include "RHI/Public/Resources/RhiResourceView.h"
#include "Vulkan/Descriptors/VulkanDescriptorWrites.h"

#include <atomic>
#include <cstdint>
#include <memory>
#include <mutex>
#include <vector>

class VulkanRhi;
class VulkanDescriptorService;
struct CompiledBinding;

class VulkanDescriptorAllocator final
{
public:
	explicit VulkanDescriptorAllocator(VulkanRhi& rhi) noexcept;
	~VulkanDescriptorAllocator() noexcept = default;

	VulkanDescriptorAllocator(const VulkanDescriptorAllocator&) = delete;
	VulkanDescriptorAllocator& operator=(const VulkanDescriptorAllocator&) = delete;
	VulkanDescriptorAllocator(VulkanDescriptorAllocator&&) = delete;
	VulkanDescriptorAllocator& operator=(VulkanDescriptorAllocator&&) = delete;

	RhiDescriptorTableHandle CreateDescriptorTable(std::vector<VulkanDescriptorEntry> entries);
	void ReleaseDescriptorTable(RhiDescriptorTableHandle tableHandle) noexcept;

	void WriteDescriptorTable(VkDescriptorSet descriptorSet, const CompiledBinding& binding, RhiDescriptorTableHandle tableBinding) noexcept;
	void WriteBufferDescriptor(VkDescriptorSet descriptorSet, const CompiledBinding& binding, VkBuffer buffer, VkDeviceSize offset, VkDeviceSize range) noexcept;
	void WriteAccelerationStructureDescriptor(VkDescriptorSet descriptorSet, const CompiledBinding& binding, VkAccelerationStructureKHR accelerationStructure) noexcept;

private:
	friend class VulkanDescriptorService;
	void BeginFrame(std::uint32_t frameIndex) noexcept;

	struct DescriptorTableReadRecord final
	{
		std::shared_ptr<const std::vector<VulkanDescriptorEntry>> Entries;
		std::uint16_t Generation = 0;
	};

	struct RecordingReadView final
	{
		std::vector<DescriptorTableReadRecord> Tables;
	};

	void PublishRecordingReadView() noexcept;

	VulkanRhi& m_rhi;
	mutable std::mutex m_registryMutex;
	std::vector<std::shared_ptr<const std::vector<VulkanDescriptorEntry>>> m_tables;
	RhiDescriptorSlots m_tableSlots;
	std::atomic<std::shared_ptr<const RecordingReadView>> m_recordingReadView;
};
