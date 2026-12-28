// How host tools report progress and failure to the person or process that started them.

#include "CookExecution/Public/CookConsole.h"

#include <iostream>
#include <syncstream>

void CookConsole::Error(std::string_view message)
{
	std::cerr << "[ERROR] " << message << '\n';
}

void CookConsole::Progress(std::string_view message)
{
	std::osyncstream(std::cout) << message << '\n' << std::flush_emit;
}
