// A message for the editor console, either a result or an error.

#pragma once

#include <string>
#include <utility>

struct ConsoleOutputRecord final
{
	bool bError = false;
	std::string Text;

	bool IsError() const noexcept { return bError; }

	static ConsoleOutputRecord Success(std::string text = {}) { return {false, std::move(text)}; }

	static ConsoleOutputRecord Error(std::string text) { return {true, std::move(text)}; }
};
