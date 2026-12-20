#pragma once

#include "Descriptors/RhiDescriptorHandles.h"

#include <cstdint>
#include <vector>

// The caller owns descriptor payloads and recycles a slot only after its native use settles.
class RhiDescriptorSlots final
{
public:
	static constexpr std::uint32_t InvalidIndex = RhiDescriptorTableHandle::MaximumRecordCount;

	std::uint32_t PrepareAllocation();
	std::uint32_t Activate(std::uint32_t index) noexcept;
	std::uint32_t Find(std::uint32_t handle) const noexcept;
	std::uint32_t Retire(std::uint32_t handle) noexcept;
	void Recycle(std::uint32_t index) noexcept;

	bool IsActive(std::uint32_t index) const noexcept { return m_slots[index].bActive; }

	std::uint16_t GetGeneration(std::uint32_t index) const noexcept { return m_slots[index].Generation; }

private:
	struct Slot final
	{
		std::uint16_t Generation = 0;
		bool bActive = false;
	};

	std::vector<Slot> m_slots;
	std::vector<std::uint32_t> m_available;
	std::uint32_t m_nextIndex = 0;
};
