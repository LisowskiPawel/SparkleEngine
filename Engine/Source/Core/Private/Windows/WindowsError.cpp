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
		if (length == 0)
		{
			return std::format("Windows error {}", error);
		}
		return std::string(Strings::TrimAsciiWhitespace(Strings::ToNarrow({message.get(), length})));
	}

	void ThrowError(std::string_view operation, DWORD error)
	{
		throw Diagnostics::Error(std::format("{}: {}", operation, DescribeError(error)));
	}

	void Require(bool bSucceeded, std::string_view operation)
	{
		if (!bSucceeded)
		{
			ThrowError(operation);
		}
	}
}
