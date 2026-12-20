#pragma once

#include "Descriptors/RhiDescriptorHandles.h"
#include "Descriptors/RhiDescriptorSlots.h"
#include "Frame/RhiFrameConstants.h"
#include "Resources/RhiResourceView.h"
#include "Vulkan/Descriptors/VulkanDescriptorWrites.h"

#include <atomic>
#include <array>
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

	void BeginFrame(std::uint32_t frameIndex) noexcept;
	RhiDescriptorTableHandle AllocateDescriptorTable(std::uint32_t descriptorCount);
	void ReleaseDescriptorTable(RhiDescriptorTableHandle tableHandle) noexcept;

	RhiGpuDescriptorHandle RegisterImageDescriptor(ERhiResourceViewKind viewKind, VkImageView imageView);
	RhiGpuDescriptorHandle RegisterBufferDescriptor(ERhiResourceViewKind viewKind, VkBuffer buffer, std::uint64_t offsetInBytes, std::uint64_t sizeInBytes);
	void ReleaseRegisteredDescriptor(RhiGpuDescriptorHandle handle) noexcept;
	void WriteSamplerDescriptor(RhiDescriptorTableHandle table, VkSampler sampler) noexcept;
	bool WriteRegisteredDescriptor(RhiDescriptorTableHandle table, std::uint32_t descriptorIndex, RhiGpuDescriptorHandle source) noexcept;

	void WriteDescriptorTable(VkDescriptorSet descriptorSet, const CompiledBinding& binding, RhiDescriptorTableBinding tableBinding) noexcept;
	void WriteDescriptorHandle(VkDescriptorSet descriptorSet, const CompiledBinding& binding, RhiGpuDescriptorHandle handle) noexcept;
	void WriteBufferDescriptor(VkDescriptorSet descriptorSet, const CompiledBinding& binding, VkBuffer buffer, VkDeviceSize offset, VkDeviceSize range) noexcept;
	void WriteAccelerationStructureDescriptor(VkDescriptorSet descriptorSet, const CompiledBinding& binding, VkAccelerationStructureKHR accelerationStructure) noexcept;

private:
	friend class VulkanDescriptorService;

	struct DescriptorTableReadRecord final
	{
		std::shared_ptr<const std::vector<VulkanDescriptorEntry>> Entries;
		std::uint16_t Generation = 0;
	};

	struct RecordingReadView final
	{
		std::vector<DescriptorTableReadRecord> Tables;
		std::shared_ptr<const std::vector<VulkanDescriptorEntry>> RegisteredDescriptors;
	};

	static VulkanDescriptorEntryKind ToImageEntryKind(ERhiResourceViewKind viewKind) noexcept;
	static VulkanDescriptorEntryKind ToBufferEntryKind(ERhiResourceViewKind viewKind) noexcept;

	RhiGpuDescriptorHandle RegisterDescriptor(const VulkanDescriptorEntry& entry);
	static std::vector<VulkanDescriptorEntry>& EditDescriptors(std::shared_ptr<std::vector<VulkanDescriptorEntry>>& descriptors);
	void PublishRecordingReadView() noexcept;
	const VulkanDescriptorEntry* FindRegisteredEntry(RhiGpuDescriptorHandle handle) const noexcept;
	std::shared_ptr<const RecordingReadView> GetRecordingReadView() const noexcept;

	VulkanRhi& m_rhi;
	mutable std::mutex m_registryMutex;
	std::uint32_t m_currentFrameIndex = 0;
	std::vector<std::shared_ptr<std::vector<VulkanDescriptorEntry>>> m_tables;
	RhiDescriptorSlots m_tableSlots;
	std::array<std::vector<std::uint32_t>, RhiFrameConstants::MaxFrameSlotCount> m_retiredTableIndices;
	std::shared_ptr<std::vector<VulkanDescriptorEntry>> m_registeredDescriptors;
	std::atomic<std::shared_ptr<const RecordingReadView>> m_recordingReadView;
	std::vector<std::uint32_t> m_freeRegisteredDescriptorIndices;
};
