// Turns failed Windows calls into engine errors that carry the system's explanation.

#include "Windows/WindowsError.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Strings/StringUtils.h"

#include <format>

namespace Windows
{
	std::string DescribeError(DWORD error)
	{
		wchar_t* buffer = nullptr;
		const DWORD flags = FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS;
		const DWORD length = FormatMessageW(flags, nullptr, error, 0, reinterpret_cast<wchar_t*>(&buffer), 0, nullptr);
		const std::unique_ptr<wchar_t, decltype(&LocalFree)> message(buffer, &LocalFree);
		const bool bMissingLength = length == 0;
		if (bMissingLength)
		{
			auto describeError = std::format("Windows error {}", error);
			return describeError;
		}

		const std::string description = Strings::ToNarrow({message.get(), length});
		const auto trimmed = Strings::TrimAsciiWhitespace(description);
		auto describeError = std::string(trimmed);
		return describeError;
	}

	void ThrowError(std::string_view operation, DWORD error)
	{
		const auto description = DescribeError(error);
		const std::string message = std::format("{}: {}", operation, description);
		throw Diagnostics::Error(message);
	}

	void Require(bool bSucceeded, std::string_view operation)
	{
		const bool bFailed = !bSucceeded;
		if (bFailed)
		{
			ThrowError(operation);
		}
	}
}
