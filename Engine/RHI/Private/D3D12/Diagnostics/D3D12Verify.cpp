#include "D3D12/Diagnostics/D3D12Verify.h"

#include "Core/Public/Diagnostics/Logger.h"
#include "Core/Public/Diagnostics/Verify.h"

#include <array>
#include <cstdio>

#include <Windows.h>

namespace D3D12Diagnostics
{
	[[noreturn]] void CheckHResult(std::int32_t result, const char* expression, const char* file, std::uint32_t line) noexcept
	{
		std::array<char, 512> systemMessage{};
		::FormatMessageA(FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS, nullptr, static_cast<DWORD>(result), 0, systemMessage.data(), static_cast<DWORD>(systemMessage.size()), nullptr);
		std::string_view suffix(systemMessage.data());
		while (!suffix.empty() && (suffix.back() == '\r' || suffix.back() == '\n'))
		{
			suffix.remove_suffix(1);
		}

		std::array<char, 1024> record{};
		std::snprintf(
		    record.data(),
		    record.size(),
		    "HRESULT 0x%08X from %s: %.*s",
		    static_cast<unsigned>(result),
		    expression != nullptr ? expression : "",
		    static_cast<int>(suffix.size()),
		    suffix.data());
		SPARKLE_DEFINE_LOG_CATEGORY_STATIC(logger, "D3D12.Verify");
		Diagnostics::Fatal(logger, file, line, record.data());
	}
}
