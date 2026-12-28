// Refers to a mesh requested for GPU residency, whether or not it has arrived yet.

#pragma once

#include <compare>
#include <cstdint>

struct GpuMeshHandle final
{
	std::uint64_t Value = 0;

	constexpr explicit operator bool() const noexcept
	{
		const bool bValid = Value != 0;
		return bValid;
	}

	constexpr auto operator<=>(const GpuMeshHandle&) const noexcept = default;
};
