#include "Descriptors/RhiDescriptorSlots.h"

#include <cassert>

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
	return RhiDescriptorTableHandle::Make(index, slot.Generation).Value;
}

std::uint32_t RhiDescriptorSlots::Find(std::uint32_t handle) const noexcept
{
	std::uint32_t index = 0;
	std::uint16_t generation = 0;
	if (!RhiDescriptorTableHandle{handle}.Decode(index, generation) || index >= m_nextIndex)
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
		if (slot.Generation != RhiDescriptorTableHandle::MaximumGeneration)
		{
			++slot.Generation;
			m_available.push_back(index);
		}
	}
	retired.clear();
	m_currentFrameIndex = frameIndex;
}
