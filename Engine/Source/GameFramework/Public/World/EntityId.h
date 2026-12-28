// Identifies one entity of the installed level.

#pragma once

#include <compare>
#include <cstdint>
#include <limits>

class GameWorldState;

class EntityId final
{
public:
	using Slot = std::uint32_t;

	static constexpr Slot InvalidSlot = (std::numeric_limits<Slot>::max)();

	constexpr EntityId() noexcept = default;

	constexpr bool IsValid() const noexcept
	{
		const bool bValid = m_slot != InvalidSlot;
		return bValid;
	}

	constexpr Slot GetSlot() const noexcept { return m_slot; }

	constexpr auto operator<=>(const EntityId&) const noexcept = default;

private:
	friend class GameWorldState;

	explicit constexpr EntityId(Slot slot) noexcept :
		m_slot(slot)
	{
	}

	Slot m_slot = InvalidSlot;
};
