#include "Vulkan/VulkanPCH.h"

#include "Vulkan/Descriptors/VulkanDescriptorTableRegistry.h"

#include "RHI/Public/Bindings/RhiBindingLayout.h"
#include "Vulkan/Device/VulkanDevice.h"
#include "Core/Public/Diagnostics/Verify.h"

#include <algorithm>
#include <utility>
#include <format>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_vulkanDescriptorAllocatorLogger, "RHI.Vulkan.DescriptorAllocator");

VulkanDescriptorTableRegistry::VulkanDescriptorTableRegistry(VulkanDevice& device) noexcept :
	m_device(device)
{
}

void VulkanDescriptorTableRegistry::BeginFrame(std::uint32_t frameIndex) noexcept
{
	std::scoped_lock lock(m_registryMutex);
	m_tableSlots.BeginFrame(frameIndex);
}

void VulkanDescriptorTableRegistry::PublishRecordingReadView() noexcept
{
	auto readView = std::make_shared<RecordingReadView>();
	{
		std::scoped_lock lock(m_registryMutex);
		readView->Tables.reserve(m_tables.size());
		for (std::uint32_t index = 0; index < m_tables.size(); ++index)
		{
			readView->Tables.push_back(DescriptorTableReadRecord{.Entries = m_tables[index], .Generation = m_tableSlots.GetGeneration(index)});
		}
	}

	std::shared_ptr<const RecordingReadView> publishedReadView = std::move(readView);
	m_recordingReadView.store(std::move(publishedReadView), std::memory_order_release);
}

RhiDescriptorTableHandle VulkanDescriptorTableRegistry::CreateDescriptorTable(std::vector<VulkanDescriptorEntry> entries)
{
	constexpr std::uint32_t maximumDescriptorsPerTable = 0xFFFFu;
	if (entries.size() > maximumDescriptorsPerTable)
	{
		return {};
	}

	std::scoped_lock lock(m_registryMutex);
	const auto index = m_tableSlots.PrepareAllocation();
	if (index == RhiDescriptorSlots::InvalidIndex)
	{
		return {};
	}
	if (index == m_tables.size())
	{
		m_tables.emplace_back();
	}
	m_tables[index] = std::make_shared<const std::vector<VulkanDescriptorEntry>>(std::move(entries));
	return RhiDescriptorTableHandle{m_tableSlots.Activate(index)};
}

void VulkanDescriptorTableRegistry::ReleaseDescriptorTable(RhiDescriptorTableHandle tableHandle) noexcept
{
	std::scoped_lock lock(m_registryMutex);
	const auto index = m_tableSlots.Retire(tableHandle.Value);
	if (index != RhiDescriptorSlots::InvalidIndex)
	{
		m_tables[index].reset();
	}
}

void VulkanDescriptorTableRegistry::WriteDescriptorTable(VkDescriptorSet descriptorSet, const RhiBindingLayoutItem& binding, RhiDescriptorTableHandle tableBinding) noexcept
{
	const std::shared_ptr<const RecordingReadView> readView = m_recordingReadView.load(std::memory_order_acquire);
	std::uint32_t tableIndex = 0;
	std::uint16_t generation = 0;
	const bool bTableAddressable = readView != nullptr && tableBinding.Decode(tableIndex, generation);
	if (!bTableAddressable || tableIndex >= readView->Tables.size())
	{
		Diagnostics::Fatal(g_vulkanDescriptorAllocatorLogger, __FILE__, __LINE__, "Vulkan descriptor-table binding cannot resolve its recording snapshot.");
	}

	const DescriptorTableReadRecord& table = readView->Tables[tableIndex];
	const bool bInvalidDescriptorTable = table.Generation != generation || table.Entries == nullptr;

	if (bInvalidDescriptorTable)
	{
		const auto failureMessage = std::format(
			"Vulkan descriptor-table binding '{}' references stale or unavailable table {} generation {} "
			"(snapshot allocated={}, generation={}, descriptor count={}).",
			binding.Name.empty() ? "<unnamed>" : binding.Name,
			tableIndex,
			generation,
			table.Entries != nullptr,
			table.Generation,
			table.Entries != nullptr ? table.Entries->size() : 0u);

		Diagnostics::Fatal(g_vulkanDescriptorAllocatorLogger, __FILE__, __LINE__, failureMessage);
	}

	const auto descriptorCount = std::min<std::size_t>(table.Entries->size(), binding.DescriptorCount);
	VulkanDescriptorWrites::Write(m_device, descriptorSet, binding, std::span(*table.Entries).first(descriptorCount));
}

void VulkanDescriptorTableRegistry::WriteBufferDescriptor(VkDescriptorSet descriptorSet, const RhiBindingLayoutItem& binding, VkBuffer buffer, VkDeviceSize offset, VkDeviceSize range) noexcept
{
	if (buffer == VK_NULL_HANDLE || range == 0)
	{
		Diagnostics::Fatal(g_vulkanDescriptorAllocatorLogger, __FILE__, __LINE__, "Vulkan buffer binding requires a descriptor set, resolved buffer, and non-zero range.");
	}

	VulkanDescriptorEntry entry{};
	entry.Type = binding.Type == RhiBindingType::ConstantBuffer ? VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER : VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
	entry.Buffer = VkDescriptorBufferInfo{.buffer = buffer, .offset = offset, .range = range};
	VulkanDescriptorWrites::Write(m_device, descriptorSet, binding, std::span<const VulkanDescriptorEntry>(&entry, 1));
}

void VulkanDescriptorTableRegistry::WriteAccelerationStructureDescriptor(VkDescriptorSet descriptorSet, const RhiBindingLayoutItem& binding, VkAccelerationStructureKHR accelerationStructure) noexcept
{
	if (accelerationStructure == VK_NULL_HANDLE)
	{
		Diagnostics::Fatal(g_vulkanDescriptorAllocatorLogger, __FILE__, __LINE__, "Vulkan acceleration-structure binding requires a descriptor set and resolved acceleration structure.");
	}

	VulkanDescriptorEntry entry{};
	entry.Type = VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR;
	entry.AccelerationStructure = accelerationStructure;
	VulkanDescriptorWrites::Write(m_device, descriptorSet, binding, std::span<const VulkanDescriptorEntry>(&entry, 1));
}
