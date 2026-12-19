#include "Console/ConsoleCommands.h"
#include "Console/ConsoleInputParser.h"
#include "Core/Public/Strings/StringUtils.h"

#include <algorithm>
#include <format>
#include <span>
#include <utility>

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
	std::string_view Usage;
};

static constexpr ConsoleCommandEntry commands[] = {
    {ConsoleCommand::Help, "Help", "Help [filter] - List console commands."},
    {ConsoleCommand::ListCVars, "ListCVars", "ListCVars [filter] - List console variables."},
    {ConsoleCommand::GetCVar, "GetCVar", "GetCVar <name> - Read a console variable."},
    {ConsoleCommand::SetCVar, "SetCVar", "SetCVar <name> <value> - Set a console variable."},
    {ConsoleCommand::CompileShaders, "CompileShaders", "CompileShaders [symbols] - Recompile and reload. Symbols exports private debug data."},
    {ConsoleCommand::ReloadShaders, "ReloadShaders", "ReloadShaders - Reload cooked shaders."}};

using Arguments = std::span<const std::string>;

static ConsoleCommandResult PrintHelp(Arguments arguments)
{
	if (arguments.size() > 1)
	{
		return ConsoleCommandResult::Error("Usage: Help [filter]");
	}

	const std::string_view filter = arguments.empty() ? std::string_view{} : arguments.front();
	std::string text;
	for (const ConsoleCommandEntry& entry : commands)
	{
		if (Strings::ContainsIgnoreCase(entry.Usage, filter))
		{
			text += entry.Usage;
			text += '\n';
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

	CVarControlRequest request;
	if (command == ConsoleCommand::ListCVars)
	{
		if (arguments.size() > 1)
		{
			return ConsoleCommandResult::Error("Usage: ListCVars [filter]");
		}
		request.Operation = CVarControlOperation::List;
		request.Filter = arguments.empty() ? std::string{} : arguments.front();
	}
	else if (command == ConsoleCommand::GetCVar)
	{
		if (arguments.size() != 1)
		{
			return ConsoleCommandResult::Error("Usage: GetCVar <name>");
		}
		request.Entries.push_back({arguments.front(), {}});
	}
	else
	{
		if (arguments.size() < 2)
		{
			return ConsoleCommandResult::Error("Usage: SetCVar <name> <value>");
		}
		request.Operation = CVarControlOperation::Set;
		request.Entries.push_back({arguments.front(), Strings::Join(arguments, " ", 1)});
	}
	return FormatVariables(executor(std::move(request)));
}

ConsoleCommandResult ConsoleCommandActions::RequestShaderCompile(bool bGenerateSymbols) const
{
	return CompileShaders ? CompileShaders(bGenerateSymbols) : ConsoleCommandResult::Error("Shader compilation owner is unavailable.");
}

static ConsoleCommandResult Execute(const ConsoleCommandActions& actions, ConsoleCommand command, Arguments arguments)
{
	switch (command)
	{
		case ConsoleCommand::Help:
			return PrintHelp(arguments);
		case ConsoleCommand::CompileShaders:
		{
			const bool bSymbols = !arguments.empty() && arguments.front() == "symbols";
			const bool bOneSymbolArgument = arguments.size() == 1 && bSymbols;
			const bool bValid = arguments.empty() || bOneSymbolArgument;
			return bValid ? actions.RequestShaderCompile(bSymbols) : ConsoleCommandResult::Error("Usage: CompileShaders [symbols]");
		}
		case ConsoleCommand::ReloadShaders:
			return actions.ReloadShaders ? actions.ReloadShaders() : ConsoleCommandResult::Error("Shader reload owner is unavailable.");
		default:
			return ExecuteVariableCommand(actions.Variables, command, arguments);
	}
}

ConsoleCommandResult ExecuteConsoleLine(const ConsoleCommandActions& actions, std::string_view input)
{
	const ConsoleParsedInput parsed = ConsoleInputParser::Parse(input);
	if (!parsed.ErrorMessage.empty())
	{
		return ConsoleCommandResult::Error(parsed.ErrorMessage);
	}
	if (parsed.Tokens.empty() || parsed.Tokens.front().empty())
	{
		return ConsoleCommandResult::Success();
	}

	const auto& name = parsed.Tokens.front();
	const auto match = [&name](const ConsoleCommandEntry& entry)
	{
		return Strings::EqualsIgnoreCase(entry.Name, name);
	};
	const auto command = std::ranges::find_if(commands, match);
	if (command != std::end(commands))
	{
		return Execute(actions, command->Command, std::span(parsed.Tokens).subspan(1));
	}
	return ConsoleCommandResult::Error("unknown command: " + name);
}
