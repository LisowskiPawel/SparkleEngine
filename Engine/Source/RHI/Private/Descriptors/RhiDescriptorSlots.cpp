// Numbers descriptors with handles that go stale on release and recycles each slot once no frame in flight can use it.

#include "RHI/Public/Descriptors/RhiDescriptorSlots.h"

#include <cassert>
#include <limits>

static constexpr std::uint32_t kGenerationShift = 16u;

bool RhiDescriptorSlots::Decode(std::uint32_t handle, std::uint32_t& outIndex, std::uint16_t& outGeneration) noexcept
{
	const std::uint32_t encodedIndex = handle & MaximumSlotCount;
	const bool bMissingEncodedIndex = encodedIndex == 0;
	if (bMissingEncodedIndex)
	{
		return false;
	}

	outIndex = encodedIndex - 1u;
	outGeneration = static_cast<std::uint16_t>(handle >> kGenerationShift);

	return true;
}

std::uint32_t RhiDescriptorSlots::PrepareAllocation()
{
	const bool bAvailableEmpty = m_available.empty();
	if (!bAvailableEmpty)
	{
		const std::uint32_t prepareAllocation = m_available.back();
		return prepareAllocation;
	}

	const bool bAtCapacity = m_nextIndex != InvalidIndex && m_nextIndex == m_slots.size();
	if (bAtCapacity)
	{
		m_slots.emplace_back();
	}

	return m_nextIndex;
}

std::uint32_t RhiDescriptorSlots::Activate(std::uint32_t index) noexcept
{
	assert(index < m_slots.size() && !m_slots[index].bActive);
	assert(index == (m_available.empty() ? m_nextIndex : m_available.back()));
	const bool bAvailableEmpty = m_available.empty();
	if (bAvailableEmpty)
	{
		++m_nextIndex;
	}
	else
	{
		m_available.pop_back();
	}

	Slot& slot = m_slots[index];
	slot.bActive = true;
	const auto activate = (static_cast<std::uint32_t>(slot.Generation) << kGenerationShift) | (index + 1u);
	return activate;
}

std::uint32_t RhiDescriptorSlots::Find(std::uint32_t handle) const noexcept
{
	std::uint32_t index = 0;
	std::uint16_t generation = 0;
	const bool bInvalidHandle = !Decode(handle, index, generation) || index >= m_nextIndex;
	if (bInvalidHandle)
	{
		return InvalidIndex;
	}

	const Slot& slot = m_slots[index];
	const auto result = slot.bActive && slot.Generation == generation ? index : InvalidIndex;
	return result;
}

std::uint32_t RhiDescriptorSlots::Retire(std::uint32_t handle) noexcept
{
	const auto index = Find(handle);
	const bool bIndexDiffers = index != InvalidIndex;
	if (bIndexDiffers)
	{
		m_slots[index].bActive = false;
		m_retired[m_currentFrameIndex].push_back(index);
	}

	return index;
}

void RhiDescriptorSlots::BeginFrame(std::uint32_t frameIndex) noexcept
{
	assert(frameIndex < m_retired.size());
	auto& retired = m_retired[frameIndex];
	for (const auto index : retired)
	{
		Slot& slot = m_slots[index];
		assert(!slot.bActive);
		const bool bGenerationDiffers = slot.Generation != std::numeric_limits<std::uint16_t>::max();
		if (bGenerationDiffers)
		{
			++slot.Generation;
			m_available.push_back(index);
		}
	}

	retired.clear();
	m_currentFrameIndex = frameIndex;
}
