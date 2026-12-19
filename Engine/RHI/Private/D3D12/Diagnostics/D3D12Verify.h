#pragma once

#include <cstdint>

namespace D3D12Diagnostics
{
	[[noreturn]] void CheckHResult(std::int32_t result, const char* expression, const char* file, std::uint32_t line) noexcept;
}

#define CHECK_D3D12(hr)                                                         \
	do                                                                          \
	{                                                                           \
		const std::int32_t _result = static_cast<std::int32_t>(hr);             \
		if (_result < 0)                                                        \
		{                                                                       \
			::D3D12Diagnostics::CheckHResult(_result, #hr, __FILE__, __LINE__); \
		}                                                                       \
	} while (0)
