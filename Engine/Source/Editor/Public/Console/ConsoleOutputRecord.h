// A message for the editor console, either a result or an error.

#pragma once

#include <string>
#include <utility>

struct ConsoleOutputRecord final
{
	bool bError = false;
	std::string Text;

	static ConsoleOutputRecord Success(std::string text = {})
	{
		ConsoleOutputRecord success = {false, std::move(text)};
		return success;
	}

	static ConsoleOutputRecord Error(std::string text)
	{
		ConsoleOutputRecord error = {true, std::move(text)};
		return error;
	}
};
