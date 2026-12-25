#pragma once

#include "RHI/Public/Descriptors/RhiDescriptorHandles.h"
#include "RHI/Public/Device/RhiFrameConstants.h"

#include <array>
#include <cstdint>
#include <span>
#include <vector>

// At frame reuse, destroy the retired native payloads before recycling their slots.
class RhiDescriptorSlots final
{
public:
	static constexpr std::uint32_t InvalidIndex = RhiDescriptorTableHandle::MaximumRecordCount;

	std::uint32_t PrepareAllocation();
	std::uint32_t Activate(std::uint32_t index) noexcept;
	std::uint32_t Find(std::uint32_t handle) const noexcept;
	std::uint32_t Retire(std::uint32_t handle) noexcept;
	std::span<const std::uint32_t> GetRetired(std::uint32_t frameIndex) const noexcept { return m_retired[frameIndex]; }
	void BeginFrame(std::uint32_t frameIndex) noexcept;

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
	std::array<std::vector<std::uint32_t>, RhiFrameConstants::MaxFrameSlotCount> m_retired;
	std::uint32_t m_currentFrameIndex = 0;
	std::uint32_t m_nextIndex = 0;
};
