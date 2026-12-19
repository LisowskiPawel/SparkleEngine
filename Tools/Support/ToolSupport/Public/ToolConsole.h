#pragma once

#include <string_view>

namespace ToolConsole
{
	inline constexpr std::string_view ErrorPrefix = "[ERROR] ";

	void Error(std::string_view message);
	void Progress(std::string_view message);
}
