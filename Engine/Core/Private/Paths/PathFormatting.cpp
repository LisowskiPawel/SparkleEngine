#include "PCH.h"

#include "Paths/PathFormatting.h"

#include <chrono>
#include <ctime>
#include <iomanip>
#include <sstream>

namespace PathFormatting
{
	std::string TimestampForFileName()
	{
		const auto now = std::chrono::system_clock::now();
		const std::time_t nowTime = std::chrono::system_clock::to_time_t(now);
		std::tm localTime{};
		localtime_s(&localTime, &nowTime);

		std::ostringstream stream;
		stream << std::put_time(&localTime, "%Y-%m-%d_%H-%M-%S");
		return stream.str();
	}

	bool IsAsciiAlphaNumeric(char character) noexcept
	{
		const bool bIsLower = character >= 'a' && character <= 'z';
		const bool bIsUpper = character >= 'A' && character <= 'Z';
		const bool bIsDigit = character >= '0' && character <= '9';
		return bIsLower || bIsUpper || bIsDigit;
	}

	std::string SanitizeLogFileStem(std::string_view segment)
	{
		std::string sanitized;
		sanitized.reserve(segment.size());
		for (const char character : segment)
		{
			const bool bAlphanumeric = IsAsciiAlphaNumeric(character);
			const bool bSeparator = character == '_' || character == '-';
			const bool bAllowedPunctuation = bSeparator || character == '.';
			if (bAlphanumeric || bAllowedPunctuation)
			{
				sanitized.push_back(character);
			}
			else if (character == ' ')
			{
				sanitized.push_back('_');
			}
		}

		return sanitized.empty() ? "Unknown" : sanitized;
	}

}
