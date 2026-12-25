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

class VulkanDevice;
class VulkanDescriptorService;
struct RhiBindingLayoutItem;

class VulkanDescriptorTableRegistry final
{
public:
	explicit VulkanDescriptorTableRegistry(VulkanDevice& device) noexcept;
	~VulkanDescriptorTableRegistry() noexcept = default;

	VulkanDescriptorTableRegistry(const VulkanDescriptorTableRegistry&) = delete;
	VulkanDescriptorTableRegistry& operator=(const VulkanDescriptorTableRegistry&) = delete;
	VulkanDescriptorTableRegistry(VulkanDescriptorTableRegistry&&) = delete;
	VulkanDescriptorTableRegistry& operator=(VulkanDescriptorTableRegistry&&) = delete;

	RhiDescriptorTableHandle CreateDescriptorTable(std::vector<VulkanDescriptorEntry> entries);
	void ReleaseDescriptorTable(RhiDescriptorTableHandle tableHandle) noexcept;

	void WriteDescriptorTable(VkDescriptorSet descriptorSet, const RhiBindingLayoutItem& binding, RhiDescriptorTableHandle tableBinding) noexcept;
	void WriteBufferDescriptor(VkDescriptorSet descriptorSet, const RhiBindingLayoutItem& binding, VkBuffer buffer, VkDeviceSize offset, VkDeviceSize range) noexcept;
	void WriteAccelerationStructureDescriptor(VkDescriptorSet descriptorSet, const RhiBindingLayoutItem& binding, VkAccelerationStructureKHR accelerationStructure) noexcept;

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

	VulkanDevice& m_device;
	mutable std::mutex m_registryMutex;
	std::vector<std::shared_ptr<const std::vector<VulkanDescriptorEntry>>> m_tables;
	RhiDescriptorSlots m_tableSlots;
	std::atomic<std::shared_ptr<const RecordingReadView>> m_recordingReadView;
};
