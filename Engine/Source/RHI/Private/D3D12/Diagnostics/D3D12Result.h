// Makes a failed HRESULT fatal with the operation's name and the system's text for the code.

#pragma once

#include "Core/Public/Diagnostics/Logger.h"

#include <d3d12.h>

#include <source_location>
#include <string_view>

class D3D12Result final
{
public:
	D3D12Result() = delete;

	static void RequireSuccess(HRESULT result, std::string_view operation, const Logging::LogCategory& logger, std::source_location caller = std::source_location::current()) noexcept;
};
