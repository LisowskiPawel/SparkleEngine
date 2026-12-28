// Identifies one material of the installed level's material table.

#pragma once

#include <compare>
#include <cstdint>
#include <limits>

struct MaterialHandle
{
	std::uint32_t Index = INVALID_INDEX;
	std::uint32_t Generation = 0;

	static constexpr std::uint32_t INVALID_INDEX = (std::numeric_limits<std::uint32_t>::max)();

	constexpr MaterialHandle() noexcept = default;

	explicit constexpr MaterialHandle(std::uint32_t slot, std::uint32_t resourceGeneration = 0) noexcept :
		Index(slot),
		Generation(resourceGeneration)
	{
	}

	constexpr bool IsValid() const noexcept
	{
		const bool bValid = Index != INVALID_INDEX;
		return bValid;
	}

	constexpr std::uint32_t GetIndex() const noexcept { return Index; }

	constexpr std::uint32_t GetGeneration() const noexcept { return Generation; }

	constexpr auto operator<=>(const MaterialHandle&) const noexcept = default;
};
