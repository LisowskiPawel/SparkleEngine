#include "Cli/ShaderCompilerCli.h"

#include "Cli/CookShadersCommand.h"
#include "Cli/ShaderCookOptions.h"
#include "Cli/ShaderCompilerExitCodes.h"
#include "Cooking/ShaderCookSettings.h"
#include "ToolConsole.h"

#include <CLI/CLI.hpp>

#include <iostream>
#include <string_view>

static int ReportArgumentFailure(const CLI::App& app, const CLI::App& cook, const CLI::ParseError& failure)
{
	if (cook.parsed())
	{
		ToolConsole::Error(failure.what());
	}
	else
	{
		std::cerr << "ShaderCompiler: " << failure.what() << '\n' << app.help();
	}
	return kExitCodeUsage;
}

int RunShaderCompiler(int argc, char** argv)
{
	CLI::App app("Cook typed shader registrations and export shader debug data.", "ShaderCompiler");
	app.set_help_flag("-h,--help", "Show help and exit; top level also accepts /?.");
	app.require_subcommand(1, 1);
	ShaderCookSettings settings;
	CLI::App& cook = *app.add_subcommand("cook", "Compile typed shader registrations into GlobalShaderMap.smap and CookedShaderLibrary.slib.");
	ConfigureShaderCookOptions(cook, settings);

	const bool bWindowsHelp = argc > 1 && std::string_view(argv[1]) == "/?";
	if (bWindowsHelp)
	{
		std::cout << app.help("", CLI::AppFormatMode::All);
		return kExitCodeSuccess;
	}

	try
	{
		app.parse(argc, argv);
	}
	catch (const CLI::CallForHelp& help)
	{
		if (!cook.parsed())
		{
			std::cout << app.help("", CLI::AppFormatMode::All);
			return kExitCodeSuccess;
		}
		return app.exit(help);
	}
	catch (const CLI::ParseError& failure)
	{
		return ReportArgumentFailure(app, cook, failure);
	}
	return CookShaders(settings);
}
