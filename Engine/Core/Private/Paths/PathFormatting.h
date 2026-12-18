#pragma once

#include <string>

namespace PathFormatting
{
	std::string TimestampForFileName();
	bool IsAsciiAlphaNumeric(char character) noexcept;
}
