// Turns failed Windows calls into engine errors that carry the system's explanation.

#pragma once

#include "Windows/WindowsHandle.h"

#include <string>
#include <string_view>

namespace Windows
{
	std::string DescribeError(DWORD error);
	[[noreturn]] void ThrowError(std::string_view operation, DWORD error = GetLastError());
	void Require(bool bSucceeded, std::string_view operation);
}
