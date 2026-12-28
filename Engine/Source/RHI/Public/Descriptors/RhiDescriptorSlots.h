// Numbers descriptors with handles that go stale on release and recycles each slot once no frame in flight can use it.

#pragma once

#include "RHI/Public/Core/RhiCapabilities.h"

#include <array>
#include <cstdint>
#include <span>
#include <vector>

// A handle value packs the slot index plus one in its low 16 bits and the slot generation in its high 16 bits; zero is the null handle.
// At frame reuse, destroy the retired native payloads before recycling their slots.
class RhiDescriptorSlots final
{
public:
	static constexpr std::uint32_t MaximumSlotCount = 0xFFFFu;
	static constexpr std::uint32_t InvalidIndex = MaximumSlotCount;

	static bool Decode(std::uint32_t handle, std::uint32_t& outIndex, std::uint16_t& outGeneration) noexcept;

	std::uint32_t PrepareAllocation();
	std::uint32_t Activate(std::uint32_t index) noexcept;
	std::uint32_t Find(std::uint32_t handle) const noexcept;
	std::uint32_t Retire(std::uint32_t handle) noexcept;

	std::span<const std::uint32_t> GetRetired(std::uint32_t frameIndex) const noexcept { return m_retired[frameIndex]; }

	void BeginFrame(std::uint32_t frameIndex) noexcept;

	std::uint16_t GetGeneration(std::uint32_t index) const noexcept { return m_slots[index].Generation; }

private:
	struct Slot final
	{
		std::uint16_t Generation = 0;
		bool bActive = false;
	};

	std::vector<Slot> m_slots;
	std::vector<std::uint32_t> m_available;
	std::array<std::vector<std::uint32_t>, kRhiMaxFrameSlotCount> m_retired;
	std::uint32_t m_currentFrameIndex = 0;
	std::uint32_t m_nextIndex = 0;
};
