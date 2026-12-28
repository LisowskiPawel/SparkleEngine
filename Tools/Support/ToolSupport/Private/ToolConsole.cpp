// How host tools report progress and failure to the person or process that started them.

#include "ToolSupport/Public/ToolConsole.h"

#include <iostream>
#include <syncstream>

void ToolConsole::Error(std::string_view message)
{
	std::cerr << "[ERROR] " << message << '\n';
}

void ToolConsole::Progress(std::string_view message)
{
	std::osyncstream(std::cout) << message << '\n' << std::flush_emit;
}
