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
}
