// Numbers descriptors with handles that go stale on release and recycles each slot once no frame in flight can use it.

#include "RHI/Public/Descriptors/RhiDescriptorSlots.h"

#include <cassert>
#include <limits>

static constexpr std::uint32_t kGenerationShift = 16u;

bool RhiDescriptorSlots::Decode(std::uint32_t handle, std::uint32_t& outIndex, std::uint16_t& outGeneration) noexcept
{
	const std::uint32_t encodedIndex = handle & MaximumSlotCount;
	if (encodedIndex == 0)
	{
		return false;
	}

	outIndex = encodedIndex - 1u;
	outGeneration = static_cast<std::uint16_t>(handle >> kGenerationShift);
	return true;
}

std::uint32_t RhiDescriptorSlots::PrepareAllocation()
{
	if (!m_available.empty())
	{
		return m_available.back();
	}
	if (m_nextIndex != InvalidIndex && m_nextIndex == m_slots.size())
	{
		m_slots.emplace_back();
	}
	return m_nextIndex;
}

std::uint32_t RhiDescriptorSlots::Activate(std::uint32_t index) noexcept
{
	assert(index < m_slots.size() && !m_slots[index].bActive);
	assert(index == (m_available.empty() ? m_nextIndex : m_available.back()));
	if (m_available.empty())
	{
		++m_nextIndex;
	}
	else
	{
		m_available.pop_back();
	}
	Slot& slot = m_slots[index];
	slot.bActive = true;
	return (static_cast<std::uint32_t>(slot.Generation) << kGenerationShift) | (index + 1u);
}

std::uint32_t RhiDescriptorSlots::Find(std::uint32_t handle) const noexcept
{
	std::uint32_t index = 0;
	std::uint16_t generation = 0;
	if (!Decode(handle, index, generation) || index >= m_nextIndex)
	{
		return InvalidIndex;
	}
	const Slot& slot = m_slots[index];
	return slot.bActive && slot.Generation == generation ? index : InvalidIndex;
}

std::uint32_t RhiDescriptorSlots::Retire(std::uint32_t handle) noexcept
{
	const auto index = Find(handle);
	if (index != InvalidIndex)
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
		if (slot.Generation != std::numeric_limits<std::uint16_t>::max())
		{
			++slot.Generation;
			m_available.push_back(index);
		}
	}
	retired.clear();
	m_currentFrameIndex = frameIndex;
}
