// The fixed-width hexadecimal text form of 64-bit identifiers, written and read back exactly.

#include "Core/Public/Formatting/HexFormat.h"

#include <charconv>
#include <format>
#include <system_error>

namespace Formatting
{
	std::string FormatHexUInt64(std::uint64_t value)
	{
		auto formatHexUInt64 = std::format("{:016X}", value);
		return formatHexUInt64;
	}

	bool TryParseHexUInt64(std::string_view text, std::uint64_t& outValue) noexcept
	{
		const char* end = text.data() + text.size();
		auto* const textBegin = text.data();
		const std::from_chars_result result = std::from_chars(textBegin, end, outValue, 16);
		const bool bComplete = result.ec == std::errc{} && result.ptr == end;
		const bool bParseHexUInt64 = bComplete && text.size() == 16;
		return bParseHexUInt64;
	}
}
