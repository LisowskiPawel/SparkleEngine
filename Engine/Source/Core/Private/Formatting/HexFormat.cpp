#include "Core/Public/Formatting/HexFormat.h"

#include <charconv>
#include <format>
#include <system_error>

namespace Formatting
{
	std::string FormatHexUInt64(std::uint64_t value)
	{
		return std::format("{:016X}", value);
	}

	bool TryParseHexUInt64(std::string_view text, std::uint64_t& outValue) noexcept
	{
		const auto* end = text.data() + text.size();
		const auto result = std::from_chars(text.data(), end, outValue, 16);
		const bool bComplete = result.ec == std::errc{} && result.ptr == end;
		return bComplete && text.size() == 16;
	}
}
