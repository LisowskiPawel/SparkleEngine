#include "PCH.h"

#include "Console/ConsoleCommands.h"
#include "Console/ConsoleCVarCommands.h"
#include "Console/ConsoleInputParser.h"
#include "Core/Public/Strings/StringUtils.h"

#include <span>

struct ConsoleCommandEntry final
{
	std::string_view Name;
	std::string_view Help;
	std::string_view ArgumentSyntax;
	ConsoleCommandResult (*Execute)(const ConsoleCommandActions&, std::span<const std::string>);
};

static ConsoleCommandResult ExecuteConsoleHelp(const ConsoleCommandActions&, std::span<const std::string> arguments);
static ConsoleCommandResult ExecuteConsoleCompileShaders(const ConsoleCommandActions& actions, std::span<const std::string> arguments);
static ConsoleCommandResult ExecuteConsoleReloadShaders(const ConsoleCommandActions& actions, std::span<const std::string>);

static constexpr ConsoleCommandEntry kCommands[] = {
    {"Help", "Lists console commands or filters command help.", "[filter]", ExecuteConsoleHelp},
    {"ListCVars",
        "Lists registered console variables.",
        "[filter]",
        [](const ConsoleCommandActions& actions, std::span<const std::string> arguments) { return ExecuteConsoleListCVars(actions.Variables, arguments); }},
    {"GetCVar",
        "Prints a console variable value.",
        "<name>",
        [](const ConsoleCommandActions& actions, std::span<const std::string> arguments) { return ExecuteConsoleGetCVar(actions.Variables, arguments); }},
    {"SetCVar",
        "Sets a console variable value.",
        "<name> <value>",
        [](const ConsoleCommandActions& actions, std::span<const std::string> arguments) { return ExecuteConsoleSetCVar(actions.Variables, arguments); }},
    {"CompileShaders", "Recompile shaders and reload on success. Use symbols to export private debug data.", "[symbols]", ExecuteConsoleCompileShaders},
    {"ReloadShaders", "Reloads the existing cooked shader files.", {}, ExecuteConsoleReloadShaders}};

static const ConsoleCommandEntry* FindCommand(std::string_view name)
{
	for (const ConsoleCommandEntry& command : kCommands)
	{
		if (Strings::EqualsIgnoreCase(command.Name, name))
		{
			return &command;
		}
	}
	return nullptr;
}

ConsoleCommandResult ConsoleCommandActions::RequestShaderCompile(bool bGenerateSymbols) const
{
	return CompileShaders ? CompileShaders(bGenerateSymbols) : ConsoleCommandResult::Error("Shader compilation owner is unavailable.");
}

ConsoleCommandResult ExecuteConsoleLine(const ConsoleCommandActions& actions, std::string_view input)
{
	const ConsoleParsedInput parsed = ConsoleInputParser::Parse(input);
	if (!parsed.bSucceeded)
	{
		return ConsoleCommandResult::Error(parsed.ErrorMessage);
	}
	if (parsed.CommandName.empty())
	{
		return ConsoleCommandResult::Success();
	}
	const ConsoleCommandEntry* command = FindCommand(parsed.CommandName);
	if (command == nullptr)
	{
		return ConsoleCommandResult::Error("unknown command: " + parsed.CommandName);
	}
	return command->Execute(actions, parsed.Arguments);
}

static ConsoleCommandResult ExecuteConsoleHelp(const ConsoleCommandActions&, std::span<const std::string> arguments)
{
	if (arguments.size() > 1)
	{
		return ConsoleCommandResult::Error("usage: Help [filter]");
	}
	const std::string_view filter = arguments.empty() ? std::string_view{} : arguments.front();
	std::string output;
	for (const ConsoleCommandEntry& command : kCommands)
	{
		const bool bCommandByFilterName = !filter.empty() && !Strings::ContainsIgnoreCase(command.Name, filter);
		const bool bCommandExcludedByFilter = bCommandByFilterName && (!Strings::ContainsIgnoreCase(command.Help, filter));

		if (bCommandExcludedByFilter)
		{
			continue;
		}
		if (!output.empty())
		{
			output += '\n';
		}
		output += command.Name;
		if (!command.ArgumentSyntax.empty())
		{
			output += ' ';
			output += command.ArgumentSyntax;
		}
		output += " - ";
		output += command.Help;
	}
	return output.empty() ? ConsoleCommandResult::Warning("no commands matched") : ConsoleCommandResult::Success(std::move(output));
}

static ConsoleCommandResult ExecuteConsoleCompileShaders(const ConsoleCommandActions& actions, std::span<const std::string> arguments)
{
	if (arguments.size() > 1 || (!arguments.empty() && arguments.front() != "symbols"))
	{
		return ConsoleCommandResult::Error("Usage: CompileShaders [symbols]");
	}
	return actions.RequestShaderCompile(!arguments.empty());
}

static ConsoleCommandResult ExecuteConsoleReloadShaders(const ConsoleCommandActions& actions, std::span<const std::string>)
{
	return actions.ReloadShaders ? actions.ReloadShaders() : ConsoleCommandResult::Error("Shader reload owner is unavailable.");
}
