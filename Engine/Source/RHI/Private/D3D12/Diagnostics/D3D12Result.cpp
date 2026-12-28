// Makes a failed HRESULT fatal with the operation's name and the system's text for the code.

#include "D3D12/Diagnostics/D3D12Result.h"

#include "Core/Public/Diagnostics/Verify.h"

#include <array>
#include <format>

void D3D12Result::RequireSuccess(HRESULT result, std::string_view operation, const Logging::LogCategory& logger, std::source_location caller) noexcept
{
	const bool bResultSucceeded = SUCCEEDED(result);
	if (bResultSucceeded)
	{
		return;
	}

	std::array<char, 512> systemText{};
	auto* const systemTextData = systemText.data();
	FormatMessageA(FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS, nullptr, static_cast<DWORD>(result), 0, systemTextData, static_cast<DWORD>(systemText.size()), nullptr);
	std::string_view systemMessage(systemText.data());
	while (!systemMessage.empty())
	{
		const char last = systemMessage.back();
		const bool bNeedsNewline = last != '\r' && last != '\n';
		if (bNeedsNewline)
		{
			break;
		}

		systemMessage.remove_suffix(1);
	}

	const std::string failureMessage = std::format("{} failed with HRESULT 0x{:08X}: {}", operation, static_cast<std::uint32_t>(result), systemMessage);
	Diagnostics::Fatal(logger, caller.file_name(), caller.line(), failureMessage);
}
