#include "ToolConsole.h"

#include <iostream>

void ToolConsole::Error(std::string_view message)
{
	std::cerr << ErrorPrefix << message << '\n';
}
