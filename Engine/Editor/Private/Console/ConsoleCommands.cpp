#include "Console/ConsoleCommands.h"
#include "Core/Public/Strings/StringUtils.h"

#include <algorithm>
#include <format>
#include <optional>
#include <span>
#include <utility>

static std::optional<std::vector<std::string>> ParseConsoleInput(std::string_view input)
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
	return quote == '\0' ? std::optional(std::move(tokens)) : std::nullopt;
}

enum class ConsoleCommand : std::uint8_t
{
	Help,
	ListCVars,
	GetCVar,
	SetCVar,
	CompileShaders,
	ReloadShaders
};

struct ConsoleCommandEntry final
{
	ConsoleCommand Command;
	std::string_view Name;
	std::string_view Syntax;
	std::string_view Description;
	std::size_t MinimumArguments;
	std::size_t MaximumArguments;
};

static constexpr ConsoleCommandEntry commands[] = {
	{ConsoleCommand::Help, "Help", "Help [filter]", "List console commands.", 0, 1},
	{ConsoleCommand::ListCVars, "ListCVars", "ListCVars [filter]", "List console variables.", 0, 1},
	{ConsoleCommand::GetCVar, "GetCVar", "GetCVar <name>", "Read a console variable.", 1, 1},
	{ConsoleCommand::SetCVar, "SetCVar", "SetCVar <name> <value>", "Set a console variable.", 2, std::dynamic_extent},
	{ConsoleCommand::CompileShaders, "CompileShaders", "CompileShaders [symbols]", "Recompile and reload. Symbols exports private debug data.", 0, 1},
	{ConsoleCommand::ReloadShaders, "ReloadShaders", "ReloadShaders", "Reload cooked shaders.", 0, 0}
};

using Arguments = std::span<const std::string>;

static ConsoleCommandResult PrintHelp(Arguments arguments)
{
	const std::string_view filter = arguments.empty() ? std::string_view{} : arguments.front();
	std::string text;
	for (const ConsoleCommandEntry& entry : commands)
	{
		const auto usage = std::format("{} - {}", entry.Syntax, entry.Description);
		if (Strings::ContainsIgnoreCase(usage, filter))
		{
			text += usage + '\n';
		}
	}
	return text.empty() ? ConsoleCommandResult::Warning("no commands matched") : ConsoleCommandResult::Success(std::move(text));
}

static ConsoleCommandResult FormatVariables(CVarControlResult result)
{
	if (!result.Error.empty())
	{
		return ConsoleCommandResult::Error(std::move(result.Error));
	}

	std::string text;
	for (const CVarControlValue& value : result.Values)
	{
		text += std::format("{} = {} ({})", value.Name, value.Value, value.Type);
		if (!value.Description.empty())
		{
			text += " - ";
			text += value.Description;
		}
		text += '\n';
	}
	return text.empty() ? ConsoleCommandResult::Warning("no CVars matched") : ConsoleCommandResult::Success(std::move(text));
}

static ConsoleCommandResult ExecuteVariableCommand(const CVarControlExecutor& executor, ConsoleCommand command, Arguments arguments)
{
	if (!executor)
	{
		return ConsoleCommandResult::Error("CVar control owner is unavailable.");
	}

	if (command == ConsoleCommand::ListCVars)
	{
		auto filter = arguments.empty() ? std::string{} : arguments.front();
		return FormatVariables(executor({.Operation = CVarControlOperation::List, .Filter = std::move(filter)}));
	}
	const bool bSet = command == ConsoleCommand::SetCVar;
	const auto operation = bSet ? CVarControlOperation::Set : CVarControlOperation::Query;
	CVarControlRequest request{.Operation = operation, .Entries = {{arguments.front(), Strings::Join(arguments, " ", 1)}}};
	return FormatVariables(executor(std::move(request)));
}

ConsoleCommandResult ConsoleCommandActions::RequestShaderCompile(bool bGenerateSymbols) const
{
	return CompileShaders ? CompileShaders(bGenerateSymbols) : ConsoleCommandResult::Error("Shader compilation owner is unavailable.");
}

static ConsoleCommandResult Execute(const ConsoleCommandActions& actions, const ConsoleCommandEntry& entry, Arguments arguments)
{
	const bool bWrongCount = arguments.size() < entry.MinimumArguments || arguments.size() > entry.MaximumArguments;
	const bool bCompileOption = entry.Command == ConsoleCommand::CompileShaders && !arguments.empty();
	if (bWrongCount || (bCompileOption && arguments.front() != "symbols"))
	{
		return ConsoleCommandResult::Error("Usage: " + std::string(entry.Syntax));
	}

	switch (entry.Command)
	{
		case ConsoleCommand::Help:
			return PrintHelp(arguments);
		case ConsoleCommand::CompileShaders:
			return actions.RequestShaderCompile(bCompileOption);
		case ConsoleCommand::ReloadShaders:
			return actions.ReloadShaders ? actions.ReloadShaders() : ConsoleCommandResult::Error("Shader reload owner is unavailable.");
		default:
			return ExecuteVariableCommand(actions.Variables, entry.Command, arguments);
	}
}

ConsoleCommandResult ExecuteConsoleLine(const ConsoleCommandActions& actions, std::string_view input)
{
	const auto tokens = ParseConsoleInput(input);
	if (!tokens)
	{
		return ConsoleCommandResult::Error("unterminated quoted string");
	}
	if (tokens->empty() || tokens->front().empty())
	{
		return ConsoleCommandResult::Success();
	}

	const auto& name = tokens->front();
	const auto match = [&name](const ConsoleCommandEntry& entry)
	{
		return Strings::EqualsIgnoreCase(entry.Name, name);
	};
	const auto command = std::ranges::find_if(commands, match);
	if (command != std::end(commands))
	{
		return Execute(actions, *command, std::span(*tokens).subspan(1));
	}
	return ConsoleCommandResult::Error("unknown command: " + name);
}
