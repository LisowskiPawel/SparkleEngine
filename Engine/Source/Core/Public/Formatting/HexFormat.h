// The fixed-width hexadecimal text form of 64-bit identifiers, written and read back exactly.

#pragma once

#include "Core/Public/CoreAPI.h"

#include <cstdint>
#include <string>
#include <string_view>

namespace Formatting
{
	SPARKLE_CORE_API std::string FormatHexUInt64(std::uint64_t value);

	// Reads the exact form written by FormatHexUInt64: 16 hexadecimal digits without a prefix.
	SPARKLE_CORE_API bool TryParseHexUInt64(std::string_view text, std::uint64_t& outValue) noexcept;
}
