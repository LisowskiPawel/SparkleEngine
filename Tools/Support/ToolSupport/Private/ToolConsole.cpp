#include "ToolConsole.h"

#include <iostream>
#include <syncstream>

void ToolConsole::Error(std::string_view message)
{
	std::cerr << ErrorPrefix << message << '\n';
}

void ToolConsole::Progress(std::string_view message)
{
	std::osyncstream(std::cout) << message << '\n' << std::flush_emit;
}
