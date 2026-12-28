// How host tools report progress and failure to the person or process that started them.

#pragma once

#include <string_view>

namespace CookConsole
{
	void Error(std::string_view message);
	void Progress(std::string_view message);
}
