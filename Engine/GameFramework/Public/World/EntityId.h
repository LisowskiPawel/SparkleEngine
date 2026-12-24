#pragma once

#include <compare>
#include <cstdint>
#include <limits>

namespace ECS
{
	class GameWorldState;
}

class EntityId final
{
public:
	using Slot = std::uint32_t;

	static constexpr Slot InvalidSlot = (std::numeric_limits<Slot>::max)();

	constexpr EntityId() noexcept = default;

	static constexpr EntityId Invalid() noexcept { return EntityId{}; }

	constexpr bool IsValid() const noexcept { return m_slot != InvalidSlot; }

	constexpr Slot GetSlot() const noexcept { return m_slot; }

	constexpr auto operator<=>(const EntityId&) const noexcept = default;

private:
	friend class ECS::GameWorldState;

	explicit constexpr EntityId(Slot slot) noexcept :
	    m_slot(slot)
	{
	}

	Slot m_slot = InvalidSlot;
};
