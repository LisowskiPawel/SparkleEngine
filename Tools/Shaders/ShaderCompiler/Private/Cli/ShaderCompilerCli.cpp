#include "Cli/ShaderCompilerCli.h"

#include "Cli/CookShadersCommand.h"
#include "Cli/ShaderCookOptions.h"
#include "Cli/ShaderCompilerExitCodes.h"
#include "Cooking/ShaderCookSettings.h"
#include "ToolConsole.h"

#include <CLI/CLI.hpp>

#include <algorithm>
#include <iostream>
#include <string>
#include <string_view>
#include <vector>

static constexpr std::string_view kUnrecognizedArgumentPrefix = "unrecognized:";

static void AppendOptionArguments(const CLI::App& command, int argc, char** argv, std::vector<std::string>& arguments)
{
	for (int index = 2; index < argc; ++index)
	{
		const std::string argument = argv[index];
		const CLI::Option* option = command.get_option_no_throw(argument);
		if (option == nullptr || option == command.get_help_ptr())
		{
			// Preserve exact spellings and stop at the first unknown token; CLI11 otherwise accepts assignments and clusters.
			arguments.push_back(std::string(kUnrecognizedArgumentPrefix) + argument);
			break;
		}
		arguments.push_back(argument);
		if (option->get_expected_min() > 0 && index + 1 < argc)
		{
			arguments.emplace_back(argv[++index]);
		}
	}
}

static std::vector<std::string> NormalizeShaderArguments(const CLI::App& cook, int argc, char** argv)
{
	std::vector<std::string> arguments;
	if (argc < 2)
	{
		return arguments;
	}

	arguments.emplace_back(argv[1]);
	if (cook.check_name(argv[1]))
	{
		AppendOptionArguments(cook, argc, argv, arguments);
	}
	std::ranges::reverse(arguments);
	return arguments;
}

static bool TryPrintHelp(const CLI::App& app, const CLI::App& cook, int argc, char** argv)
{
	if (argc < 2)
	{
		return false;
	}

	const bool bTopLevelHelp = app.get_help_ptr()->check_name(argv[1]) || std::string_view(argv[1]) == "/?";
	if (bTopLevelHelp)
	{
		std::cout << app.help("", CLI::AppFormatMode::All);
		return true;
	}
	const bool bCookHelp = argc == 3 && cook.check_name(argv[1]);
	if (bCookHelp && cook.get_help_ptr()->check_name(argv[2]))
	{
		std::cout << cook.help(app.get_name());
		return true;
	}
	return false;
}

static void PrintArgumentFailure(const CLI::App& app, const CLI::App& cook, const CLI::ParseError& failure)
{
	std::string reason = failure.what();
	const std::size_t prefix = reason.find(kUnrecognizedArgumentPrefix);
	if (prefix != std::string::npos)
	{
		reason.erase(prefix, kUnrecognizedArgumentPrefix.size());
	}
	if (cook.parsed())
	{
		ToolConsole::Error(reason);
		return;
	}

	std::cerr << "ShaderCompiler: " << reason << '\n';
	if (app.get_subcommands().empty())
	{
		std::cerr << app.help();
	}
}

int RunShaderCompiler(int argc, char** argv)
{
	CLI::App app("Cook typed shader registrations and export shader debug data.", "ShaderCompiler");
	app.set_help_flag("-h,--help", "Show help and exit; top level also accepts /?.");
	app.require_subcommand(1, 1);
	ShaderCookSettings settings;
	CLI::App* cook = app.add_subcommand("cook", "Compile typed shader registrations into GlobalShaderMap.smap and CookedShaderLibrary.slib.");
	ConfigureShaderCookOptions(*cook, settings);

	cook->subcommand_fallthrough(false);

	const bool bHelpPrinted = TryPrintHelp(app, *cook, argc, argv);
	if (bHelpPrinted)
	{
		return kExitCodeSuccess;
	}

	try
	{
		std::vector<std::string> arguments = NormalizeShaderArguments(*cook, argc, argv);
		app.parse(arguments);
	}
	catch (const CLI::ParseError& failure)
	{
		PrintArgumentFailure(app, *cook, failure);
		return kExitCodeUsage;
	}
	return CookShaders(settings);
}
