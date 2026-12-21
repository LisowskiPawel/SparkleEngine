#include "Vulkan/VulkanPCH.h"

#include "Vulkan/Descriptors/VulkanDescriptorAllocator.h"

#include "Bindings/RenderBindingLayout.h"
#include "Vulkan/Descriptors/VulkanDescriptorHandles.h"
#include "Vulkan/Device/VulkanRhi.h"
#include "Core/Public/Diagnostics/Verify.h"

#include <algorithm>
#include <utility>
#include <array>
#include <format>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_vulkanDescriptorAllocatorLogger, "RHI.Vulkan.DescriptorAllocator");

VulkanDescriptorAllocator::VulkanDescriptorAllocator(VulkanRhi& rhi) noexcept :
	m_rhi(rhi),
	m_registeredDescriptors(std::make_shared<std::vector<VulkanDescriptorEntry>>())
{
	PublishRecordingReadView();
}

void VulkanDescriptorAllocator::BeginFrame(std::uint32_t frameIndex) noexcept
{
	if (frameIndex >= m_retiredTableIndices.size())
	{
		return;
	}

	{
		std::scoped_lock lock(m_registryMutex);
		for (const std::uint32_t tableIndex : m_retiredTableIndices[frameIndex])
		{
			m_tableSlots.Recycle(tableIndex);
		}
		m_retiredTableIndices[frameIndex].clear();
		m_currentFrameIndex = frameIndex;
	}
}

void VulkanDescriptorAllocator::PublishRecordingReadView() noexcept
{
	auto readView = std::make_shared<RecordingReadView>();
	{
		std::scoped_lock lock(m_registryMutex);
		readView->Tables.reserve(m_tables.size());
		for (std::uint32_t index = 0; index < m_tables.size(); ++index)
		{
			readView->Tables.push_back(DescriptorTableReadRecord{.Entries = m_tables[index], .Generation = m_tableSlots.GetGeneration(index)});
		}
		readView->RegisteredDescriptors = m_registeredDescriptors;
	}

	std::shared_ptr<const RecordingReadView> publishedReadView = std::move(readView);
	m_recordingReadView.store(std::move(publishedReadView), std::memory_order_release);
}

RhiDescriptorTableHandle VulkanDescriptorAllocator::AllocateDescriptorTable(std::uint32_t descriptorCount)
{
	constexpr std::uint32_t maximumDescriptorsPerTable = 0xFFFFu;
	if (descriptorCount == 0 || descriptorCount > maximumDescriptorsPerTable)
	{
		return {};
	}

	std::scoped_lock lock(m_registryMutex);
	const auto index = m_tableSlots.PrepareAllocation();
	if (index == RhiDescriptorSlots::InvalidIndex)
	{
		return {};
	}
	auto entries = std::make_shared<std::vector<VulkanDescriptorEntry>>(descriptorCount);
	if (index == m_tables.size())
	{
		m_tables.emplace_back();
	}
	m_tables[index] = std::move(entries);
	return RhiDescriptorTableHandle{m_tableSlots.Activate(index)};
}

void VulkanDescriptorAllocator::ReleaseDescriptorTable(RhiDescriptorTableHandle tableHandle) noexcept
{
	std::scoped_lock lock(m_registryMutex);
	const auto index = m_tableSlots.Retire(tableHandle.Value);
	if (index != RhiDescriptorSlots::InvalidIndex)
	{
		m_tables[index].reset();
		m_retiredTableIndices[m_currentFrameIndex].push_back(index);
	}
}

RhiGpuDescriptorHandle VulkanDescriptorAllocator::RegisterImageDescriptor(ERhiResourceViewKind viewKind, VkImageView imageView)
{
	if (imageView == VK_NULL_HANDLE)
	{
		return {};
	}

	VulkanDescriptorEntry entry{};
	entry.Kind = ToImageEntryKind(viewKind);
	entry.Image = VkDescriptorImageInfo{.sampler = VK_NULL_HANDLE, .imageView = imageView, .imageLayout = VulkanDescriptorWrites::ToImageLayout(entry.Kind)};
	return RegisterDescriptor(entry);
}

RhiGpuDescriptorHandle VulkanDescriptorAllocator::RegisterBufferDescriptor(ERhiResourceViewKind viewKind, VkBuffer buffer, std::uint64_t offsetInBytes, std::uint64_t sizeInBytes)
{
	if (buffer == VK_NULL_HANDLE || sizeInBytes == 0)
	{
		return {};
	}

	VulkanDescriptorEntry entry{};
	entry.Kind = ToBufferEntryKind(viewKind);
	entry.Buffer = VkDescriptorBufferInfo{.buffer = buffer, .offset = offsetInBytes, .range = sizeInBytes};
	return RegisterDescriptor(entry);
}

RhiGpuDescriptorHandle VulkanDescriptorAllocator::RegisterDescriptor(const VulkanDescriptorEntry& entry)
{
	std::scoped_lock lock(m_registryMutex);
	std::vector<VulkanDescriptorEntry>& descriptors = EditDescriptors(m_registeredDescriptors);
	if (!m_freeRegisteredDescriptorIndices.empty())
	{
		const std::uint32_t index = m_freeRegisteredDescriptorIndices.back();
		m_freeRegisteredDescriptorIndices.pop_back();
		descriptors[index] = entry;
		return VulkanDescriptorHandles::MakeGpuDescriptorHandle(index);
	}

	descriptors.push_back(entry);
	return VulkanDescriptorHandles::MakeGpuDescriptorHandle(static_cast<std::uint32_t>(descriptors.size() - 1));
}

void VulkanDescriptorAllocator::ReleaseRegisteredDescriptor(RhiGpuDescriptorHandle handle) noexcept
{
	std::uint32_t index = 0;
	if (!VulkanDescriptorHandles::DecodeGpuDescriptorHandle(handle, index))
	{
		return;
	}

	std::scoped_lock lock(m_registryMutex);
	std::vector<VulkanDescriptorEntry>& descriptors = EditDescriptors(m_registeredDescriptors);
	if (index >= descriptors.size())
	{
		return;
	}
	if (descriptors[index].Kind == VulkanDescriptorEntryKind::Empty)
	{
		return;
	}
	descriptors[index] = VulkanDescriptorEntry{};
	m_freeRegisteredDescriptorIndices.push_back(index);
}

void VulkanDescriptorAllocator::WriteSamplerDescriptor(RhiDescriptorTableHandle table, VkSampler sampler) noexcept
{
	if (sampler == VK_NULL_HANDLE)
	{
		Diagnostics::Fatal(g_vulkanDescriptorAllocatorLogger, __FILE__, __LINE__, "Vulkan sampler write requires a valid destination descriptor and sampler.");
	}

	std::scoped_lock lock(m_registryMutex);
	const auto index = m_tableSlots.Find(table.Value);
	if (index == RhiDescriptorSlots::InvalidIndex)
	{
		Diagnostics::Fatal(g_vulkanDescriptorAllocatorLogger, __FILE__, __LINE__, "Vulkan sampler write references an unavailable descriptor table entry.");
	}
	std::vector<VulkanDescriptorEntry>& entries = EditDescriptors(m_tables[index]);
	VulkanDescriptorEntry& entry = entries.front();
	entry.Kind = VulkanDescriptorEntryKind::Sampler;
	entry.Image = VkDescriptorImageInfo{.sampler = sampler, .imageView = VK_NULL_HANDLE, .imageLayout = VK_IMAGE_LAYOUT_UNDEFINED};
}

bool VulkanDescriptorAllocator::WriteRegisteredDescriptor(RhiDescriptorTableHandle tableHandle, std::uint32_t descriptorIndex, RhiGpuDescriptorHandle source) noexcept
{
	std::scoped_lock lock(m_registryMutex);
	const auto tableIndex = m_tableSlots.Find(tableHandle.Value);
	const VulkanDescriptorEntry* const sourceEntry = FindRegisteredEntry(source);
	const bool bDestinationAvailable = tableIndex != RhiDescriptorSlots::InvalidIndex && descriptorIndex < m_tables[tableIndex]->size();
	const bool bSourceAvailable = sourceEntry != nullptr && sourceEntry->Kind != VulkanDescriptorEntryKind::Empty;

	if (!bDestinationAvailable || !bSourceAvailable)
	{
		return false;
	}

	EditDescriptors(m_tables[tableIndex])[descriptorIndex] = *sourceEntry;
	return true;
}

void VulkanDescriptorAllocator::WriteDescriptorTable(VkDescriptorSet descriptorSet, const CompiledBinding& binding, RhiDescriptorTableBinding tableBinding) noexcept
{
	const std::shared_ptr<const RecordingReadView> readView = GetRecordingReadView();
	std::uint32_t tableIndex = 0;
	std::uint16_t generation = 0;
	if (readView == nullptr || !tableBinding.Table.Decode(tableIndex, generation) || tableIndex >= readView->Tables.size())
	{
		Diagnostics::Fatal(g_vulkanDescriptorAllocatorLogger, __FILE__, __LINE__, "Vulkan descriptor-table binding cannot resolve its recording snapshot.");
	}

	const DescriptorTableReadRecord& table = readView->Tables[tableIndex];
	const bool bInvalidDescriptorTable = table.Generation != generation || table.Entries == nullptr || tableBinding.DescriptorIndex >= table.Entries->size();

	if (bInvalidDescriptorTable)
	{
		const auto failureMessage = std::format(
			"Vulkan descriptor-table binding '{}' references stale or unavailable table {} generation {} "
			"(snapshot allocated={}, generation={}, descriptor count={}, first descriptor={}).",
			binding.Name.empty() ? "<unnamed>" : binding.Name.c_str(),
			tableIndex,
			generation,
			table.Entries != nullptr,
			table.Generation,
			table.Entries != nullptr ? table.Entries->size() : 0u,
			tableBinding.DescriptorIndex);

		Diagnostics::Fatal(g_vulkanDescriptorAllocatorLogger, __FILE__, __LINE__, failureMessage);
	}

	const std::size_t availableDescriptorCount = table.Entries->size() - tableBinding.DescriptorIndex;
	const std::size_t descriptorCount = std::min<std::size_t>(availableDescriptorCount, binding.DescriptorCount);
	VulkanDescriptorWrites::Write(m_rhi.GetDevice(), descriptorSet, binding, std::span<const VulkanDescriptorEntry>(table.Entries->data() + tableBinding.DescriptorIndex, descriptorCount));
}

void VulkanDescriptorAllocator::WriteDescriptorHandle(VkDescriptorSet descriptorSet, const CompiledBinding& binding, RhiGpuDescriptorHandle handle) noexcept
{
	const std::shared_ptr<const RecordingReadView> readView = GetRecordingReadView();
	std::uint32_t descriptorIndex = 0;
	const bool bDescriptorViewAvailable = readView != nullptr && readView->RegisteredDescriptors != nullptr;
	const bool bDescriptorDecoded = bDescriptorViewAvailable && VulkanDescriptorHandles::DecodeGpuDescriptorHandle(handle, descriptorIndex);
	const bool bDescriptorInRange = bDescriptorDecoded && descriptorIndex < readView->RegisteredDescriptors->size();

	if (!bDescriptorInRange)
	{
		Diagnostics::Fatal(g_vulkanDescriptorAllocatorLogger, __FILE__, __LINE__, "Vulkan descriptor-handle binding cannot resolve its recording snapshot.");
	}

	const VulkanDescriptorEntry& entry = (*readView->RegisteredDescriptors)[descriptorIndex];
	VulkanDescriptorWrites::Write(m_rhi.GetDevice(), descriptorSet, binding, std::span<const VulkanDescriptorEntry>(&entry, 1));
}

void VulkanDescriptorAllocator::WriteBufferDescriptor(VkDescriptorSet descriptorSet, const CompiledBinding& binding, VkBuffer buffer, VkDeviceSize offset, VkDeviceSize range) noexcept
{
	if (buffer == VK_NULL_HANDLE || range == 0)
	{
		Diagnostics::Fatal(g_vulkanDescriptorAllocatorLogger, __FILE__, __LINE__, "Vulkan buffer binding requires a descriptor set, resolved buffer, and non-zero range.");
	}

	VulkanDescriptorEntry entry{};
	entry.Kind = binding.Type == CompiledBindingType::ConstantBuffer ? VulkanDescriptorEntryKind::UniformBuffer : VulkanDescriptorEntryKind::StorageBuffer;
	entry.Buffer = VkDescriptorBufferInfo{.buffer = buffer, .offset = offset, .range = range};
	VulkanDescriptorWrites::Write(m_rhi.GetDevice(), descriptorSet, binding, std::span<const VulkanDescriptorEntry>(&entry, 1));
}

void VulkanDescriptorAllocator::WriteAccelerationStructureDescriptor(VkDescriptorSet descriptorSet, const CompiledBinding& binding, VkAccelerationStructureKHR accelerationStructure) noexcept
{
	if (accelerationStructure == VK_NULL_HANDLE)
	{
		Diagnostics::Fatal(g_vulkanDescriptorAllocatorLogger, __FILE__, __LINE__, "Vulkan acceleration-structure binding requires a descriptor set and resolved acceleration structure.");
	}

	VulkanDescriptorEntry entry{};
	entry.Kind = VulkanDescriptorEntryKind::AccelerationStructure;
	entry.AccelerationStructure = accelerationStructure;
	VulkanDescriptorWrites::Write(m_rhi.GetDevice(), descriptorSet, binding, std::span<const VulkanDescriptorEntry>(&entry, 1));
}

VulkanDescriptorEntryKind VulkanDescriptorAllocator::ToImageEntryKind(ERhiResourceViewKind viewKind) noexcept
{
	switch (viewKind)
	{
		case ERhiResourceViewKind::TextureUnorderedAccess:
			return VulkanDescriptorEntryKind::StorageImage;
		case ERhiResourceViewKind::TextureShaderResource:
			return VulkanDescriptorEntryKind::SampledImage;
		default:
			Diagnostics::Fatal(g_vulkanDescriptorAllocatorLogger, __FILE__, __LINE__, "Unsupported Vulkan image descriptor kind.");
	}
}

VulkanDescriptorEntryKind VulkanDescriptorAllocator::ToBufferEntryKind(ERhiResourceViewKind viewKind) noexcept
{
	switch (viewKind)
	{
		case ERhiResourceViewKind::BufferUnorderedAccess:
			return VulkanDescriptorEntryKind::StorageBuffer;
		case ERhiResourceViewKind::BufferShaderResource:
			return VulkanDescriptorEntryKind::StorageBuffer;
		default:
			Diagnostics::Fatal(g_vulkanDescriptorAllocatorLogger, __FILE__, __LINE__, "Unsupported Vulkan buffer descriptor kind.");
	}
}

std::vector<VulkanDescriptorEntry>& VulkanDescriptorAllocator::EditDescriptors(std::shared_ptr<std::vector<VulkanDescriptorEntry>>& descriptors)
{
	if (descriptors.use_count() != 1)
	{
		descriptors = std::make_shared<std::vector<VulkanDescriptorEntry>>(*descriptors);
	}
	return *descriptors;
}

const VulkanDescriptorEntry* VulkanDescriptorAllocator::FindRegisteredEntry(RhiGpuDescriptorHandle handle) const noexcept
{
	if (m_registeredDescriptors == nullptr)
	{
		return nullptr;
	}

	std::uint32_t index = 0;
	if (!VulkanDescriptorHandles::DecodeGpuDescriptorHandle(handle, index) || index >= m_registeredDescriptors->size())
	{
		return nullptr;
	}
	return &(*m_registeredDescriptors)[index];
}

std::shared_ptr<const VulkanDescriptorAllocator::RecordingReadView> VulkanDescriptorAllocator::GetRecordingReadView() const noexcept
{
	return m_recordingReadView.load(std::memory_order_acquire);
}
