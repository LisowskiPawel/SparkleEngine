// The editor console's command language: which commands exist and what each asks of the host.

#include "Console/ConsoleCommands.h"
#include "Core/Public/Strings/StringUtils.h"

#include <algorithm>
#include <format>
#include <optional>
#include <utility>

struct ConsoleCommand final
{
	std::string_view Name;
	std::string_view Syntax;
	std::string_view Description;
	// No result reports the command's syntax.
	std::optional<ConsoleOutputRecord> (*Execute)(const ConsoleCommandActions& actions, std::string_view argument);
};

static std::pair<std::string_view, std::string_view> SplitFirstToken(std::string_view text)
{
	text = Strings::TrimAsciiWhitespace(text);
	const auto end = std::ranges::find_if(text, Strings::IsAsciiWhitespace);
	const std::string_view token(text.begin(), end);
	const auto tokenLength = token.size();
	return {token, Strings::TrimAsciiWhitespace(text.substr(tokenLength))};
}

static ConsoleOutputRecord ExecuteVariables(const ConsoleCommandActions& actions, ConsoleVariableControlRequest request)
{
	ConsoleVariableControlResult result = actions.Variables(std::move(request));
	if (!result.Error.empty())
	{
		return ConsoleOutputRecord::Error(std::move(result.Error));
	}

	std::string text;
	for (const ConsoleVariableControlValue& value : result.Values)
	{
		const std::string_view separator = value.Description.empty() ? "" : " - ";
		text += std::format("{} = {} ({}){}{}\n", value.Name, value.Value, value.Type, separator, value.Description);
	}
	return ConsoleOutputRecord::Success(text.empty() ? "no CVars matched" : std::move(text));
}

static std::optional<ConsoleOutputRecord> ListVariables(const ConsoleCommandActions& actions, std::string_view filter)
{
	return ExecuteVariables(actions, {.Operation = ConsoleVariableControlOperation::List, .Filter = Strings::UnquoteCopy(filter)});
}

static std::optional<ConsoleOutputRecord> GetVariable(const ConsoleCommandActions& actions, std::string_view name)
{
	if (name.empty())
	{
		return std::nullopt;
	}
	return ExecuteVariables(actions, {.Operation = ConsoleVariableControlOperation::Query, .Entries = {{Strings::UnquoteCopy(name), {}}}});
}

static std::optional<ConsoleOutputRecord> SetVariable(const ConsoleCommandActions& actions, std::string_view argument)
{
	const auto [name, value] = SplitFirstToken(argument);
	if (value.empty())
	{
		return std::nullopt;
	}
	return ExecuteVariables(actions, {.Operation = ConsoleVariableControlOperation::Set, .Entries = {{Strings::UnquoteCopy(name), Strings::UnquoteCopy(value)}}});
}

static std::optional<ConsoleOutputRecord> CompileShaders(const ConsoleCommandActions& actions, std::string_view option)
{
	const bool bGenerateSymbols = option == "symbols";
	if (!bGenerateSymbols && !option.empty())
	{
		return std::nullopt;
	}
	return actions.RequestShaderCompile(bGenerateSymbols);
}

static std::optional<ConsoleOutputRecord> ReloadShaders(const ConsoleCommandActions& actions, std::string_view argument)
{
	if (!argument.empty())
	{
		return std::nullopt;
	}
	return actions.ReloadShaders();
}

static std::optional<ConsoleOutputRecord> PrintHelp(const ConsoleCommandActions& actions, std::string_view filter);

static constexpr ConsoleCommand commands[] = {
	{"Help", "Help [filter]", "List console commands.", PrintHelp},
	{"ListCVars", "ListCVars [filter]", "List console variables.", ListVariables},
	{"GetCVar", "GetCVar <name>", "Read a console variable.", GetVariable},
	{"SetCVar", "SetCVar <name> <value>", "Set a console variable.", SetVariable},
	{"CompileShaders", "CompileShaders [symbols]", "Recompile and reload. Symbols exports private debug data.", CompileShaders},
	{"ReloadShaders", "ReloadShaders", "Reload cooked shaders.", ReloadShaders}};

static std::optional<ConsoleOutputRecord> PrintHelp(const ConsoleCommandActions&, std::string_view filter)
{
	std::string text;
	for (const ConsoleCommand& command : commands)
	{
		const std::string usage = std::format("{} - {}\n", command.Syntax, command.Description);
		if (Strings::ContainsIgnoreCase(usage, filter))
		{
			text += usage;
		}
	}
	return ConsoleOutputRecord::Success(text.empty() ? "no commands matched" : std::move(text));
}

ConsoleOutputRecord ConsoleCommandActions::RequestShaderCompile(bool bGenerateSymbols) const
{
	return CompileShaders ? CompileShaders(bGenerateSymbols) : ConsoleOutputRecord::Error("Shader compilation owner is unavailable.");
}

ConsoleOutputRecord ExecuteConsoleLine(const ConsoleCommandActions& actions, std::string_view line)
{
	const auto [name, argument] = SplitFirstToken(line);
	const auto command = std::ranges::find_if(commands, [name](const ConsoleCommand& entry) { return Strings::EqualsIgnoreCase(entry.Name, name); });
	if (command == std::end(commands))
	{
		const std::string message = std::format("unknown command: {}", name);
		return ConsoleOutputRecord::Error(message);
	}
	const std::optional<ConsoleOutputRecord> result = command->Execute(actions, argument);
	if (result)
	{
		return *result;
	}
	const std::string usage = std::format("Usage: {}", command->Syntax);
	return ConsoleOutputRecord::Error(usage);
}
