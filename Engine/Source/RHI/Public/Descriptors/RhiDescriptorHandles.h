#pragma once

#include "RHI/Public/Core/RhiGenerationalHandle.h"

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

struct RhiDescriptorTableHandleTag;
using RhiDescriptorTableHandle = RhiGenerationalHandle<RhiDescriptorTableHandleTag>;
