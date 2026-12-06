#pragma once

#include <string>
#include <string_view>

namespace PathFormatting
{
	std::string TimestampForFileName();
	bool IsAsciiAlphaNumeric(char character) noexcept;
	std::string SanitizeLogFileStem(std::string_view segment);
}
