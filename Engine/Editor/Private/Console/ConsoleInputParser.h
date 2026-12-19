#pragma once

#include <string>
#include <string_view>
#include <vector>

struct ConsoleParsedInput final
{
	std::vector<std::string> Tokens;
	std::string ErrorMessage;
};

namespace ConsoleInputParser
{
	ConsoleParsedInput Parse(std::string_view input);
}
