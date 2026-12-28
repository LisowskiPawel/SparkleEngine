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
	std::pair<std::string_view, std::string_view> splitFirstToken = {token, Strings::TrimAsciiWhitespace(text.substr(tokenLength))};
	return splitFirstToken;
}

static ConsoleOutputRecord ExecuteVariables(const ConsoleCommandActions& actions, ConsoleVariableControlRequest request)
{
	ConsoleVariableControlResult result = actions.Variables(std::move(request));
	const bool bErrorEmpty = result.Error.empty();
	if (!bErrorEmpty)
	{
		auto executeVariables = ConsoleOutputRecord::Error(std::move(result.Error));
		return executeVariables;
	}

	std::string text;
	for (const ConsoleVariableControlValue& value : result.Values)
	{
		const std::string_view separator = value.Description.empty() ? "" : " - ";
		text += std::format("{} = {} ({}){}{}\n", value.Name, value.Value, value.Type, separator, value.Description);
	}

	auto executeVariables = ConsoleOutputRecord::Success(text.empty() ? "no CVars matched" : std::move(text));
	return executeVariables;
}

static std::optional<ConsoleOutputRecord> ListVariables(const ConsoleCommandActions& actions, std::string_view filter)
{
	auto listVariables = ExecuteVariables(actions, {.Operation = ConsoleVariableControlOperation::List, .Filter = Strings::UnquoteCopy(filter)});
	return listVariables;
}

static std::optional<ConsoleOutputRecord> GetVariable(const ConsoleCommandActions& actions, std::string_view name)
{
	const bool bNameEmpty = name.empty();
	if (bNameEmpty)
	{
		return std::nullopt;
	}

	auto variable = ExecuteVariables(actions, {.Operation = ConsoleVariableControlOperation::Query, .Entries = {{Strings::UnquoteCopy(name), {}}}});
	return variable;
}

static std::optional<ConsoleOutputRecord> SetVariable(const ConsoleCommandActions& actions, std::string_view argument)
{
	const auto [name, value] = SplitFirstToken(argument);
	const bool bValueEmpty = value.empty();
	if (bValueEmpty)
	{
		return std::nullopt;
	}

	auto setVariable = ExecuteVariables(actions, {.Operation = ConsoleVariableControlOperation::Set, .Entries = {{Strings::UnquoteCopy(name), Strings::UnquoteCopy(value)}}});
	return setVariable;
}

static std::optional<ConsoleOutputRecord> CompileShaders(const ConsoleCommandActions& actions, std::string_view option)
{
	const bool bGenerateSymbols = option == "symbols";
	const bool bUnexpectedOption = !bGenerateSymbols && !option.empty();
	if (bUnexpectedOption)
	{
		return std::nullopt;
	}

	auto compileShaders = actions.RequestShaderCompile(bGenerateSymbols);
	return compileShaders;
}

static std::optional<ConsoleOutputRecord> ReloadShaders(const ConsoleCommandActions& actions, std::string_view argument)
{
	const bool bArgumentEmpty = argument.empty();
	if (!bArgumentEmpty)
	{
		return std::nullopt;
	}

	auto reloadShaders = actions.ReloadShaders();
	return reloadShaders;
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
		const bool bContainsIgnoreCase = Strings::ContainsIgnoreCase(usage, filter);
		if (bContainsIgnoreCase)
		{
			text += usage;
		}
	}

	auto printHelp = ConsoleOutputRecord::Success(text.empty() ? "no commands matched" : std::move(text));
	return printHelp;
}

ConsoleOutputRecord ConsoleCommandActions::RequestShaderCompile(bool bGenerateSymbols) const
{
	const auto requestShaderCompile = CompileShaders ? CompileShaders(bGenerateSymbols) : ConsoleOutputRecord::Error("Shader compilation owner is unavailable.");
	return requestShaderCompile;
}

ConsoleOutputRecord ExecuteConsoleLine(const ConsoleCommandActions& actions, std::string_view line)
{
	const auto [name, argument] = SplitFirstToken(line);
	const auto command = std::ranges::find_if(
		commands,
		[name](const ConsoleCommand& entry)
		{
			const bool bMatches = Strings::EqualsIgnoreCase(entry.Name, name);
			return bMatches;
		});
	const bool bMissingCommand = command == std::end(commands);
	if (bMissingCommand)
	{
		const std::string message = std::format("unknown command: {}", name);
		auto executeConsoleLine = ConsoleOutputRecord::Error(message);
		return executeConsoleLine;
	}

	const std::optional<ConsoleOutputRecord> result = command->Execute(actions, argument);
	const bool bHasResult = static_cast<bool>(result);
	if (bHasResult)
	{
		return *result;
	}

	const std::string usage = std::format("Usage: {}", command->Syntax);
	auto executeConsoleLine = ConsoleOutputRecord::Error(usage);
	return executeConsoleLine;
}
