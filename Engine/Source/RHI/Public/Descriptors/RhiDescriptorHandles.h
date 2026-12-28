// Identifies descriptors for command recording without exposing native ones.

#pragma once

#include <cstdint>

struct RhiCpuDescriptorHandle
{
	std::uintptr_t Value = 0;

	constexpr explicit operator bool() const noexcept { return Value != 0; }
};

struct RhiGpuDescriptorHandle
{
	std::uint64_t Value = 0;

	constexpr explicit operator bool() const noexcept { return Value != 0; }
};

struct RhiDescriptorTableHandle
{
	std::uint32_t Value = 0;

	constexpr explicit operator bool() const noexcept { return Value != 0; }

	constexpr bool operator==(const RhiDescriptorTableHandle&) const noexcept = default;
};
