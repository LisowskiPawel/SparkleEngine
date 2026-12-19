#include "Console/ConsoleInputParser.h"
#include "Core/Public/Strings/StringUtils.h"

#include <utility>

ConsoleParsedInput ConsoleInputParser::Parse(std::string_view input)
{
	std::vector<std::string> tokens;
	char quote = '\0';
	bool bInToken = false;
	for (std::size_t cursor = 0; cursor < input.size(); ++cursor)
	{
		const char character = input[cursor];
		if (!quote && Strings::IsAsciiWhitespace(character))
		{
			bInToken = false;
			continue;
		}
		if (!bInToken)
		{
			tokens.emplace_back();
			bInToken = true;
		}

		const bool bEscaped = character == '\\' && cursor + 1 < input.size();
		const bool bQuoteDelimiter = character == '"' || character == '\'';
		const bool bOpeningQuote = !quote && bQuoteDelimiter;
		if (bEscaped)
		{
			tokens.back() += input[++cursor];
		}
		else if (bOpeningQuote)
		{
			quote = character;
		}
		else if (quote == character && quote != '\0')
		{
			quote = '\0';
		}
		else
		{
			tokens.back() += character;
		}
	}
	if (quote != '\0')
	{
		return {.ErrorMessage = "unterminated quoted string"};
	}
	return {.Tokens = std::move(tokens)};
}
