#include "Assets/Public/Workspace/WorkspacePaths.h"
#include "Cli/ShaderCookOptions.h"
#include "Cooking/CookShaders.h"
#include "Cooking/ShaderCookSettings.h"
#include "Core/Public/Environment/EnvironmentVariables.h"
#include "Core/Public/Strings/StringUtils.h"
#include "ToolConsole.h"
#include "ToolMain.h"
#include "ToolOutputPaths.h"

#include <CLI/CLI.hpp>

#include <exception>

static constexpr int kExitCodeUsage = 1;
static constexpr int kExitCodeNoWork = 2;
static constexpr int kExitCodeCookFailure = 6;

static int RunShaderCompiler(int argc, char** argv)
{
	CLI::App app("Cook typed shader registrations and export shader debug data.", "ShaderCompiler");
	app.set_help_flag("-?,-h,--help", "Show help and exit.");
	app.require_subcommand(1, 1);
	ShaderCookSettings settings;
	ConfigureShaderCookOptions(*app.add_subcommand("cook", "Compile typed shader registrations into GlobalShaderMap.smap and CookedShaderLibrary.slib."), settings);
	try
	{
		app.parse(argc, argv);
	}
	catch (const CLI::ParseError& result)
	{
		return app.exit(result) == 0 ? 0 : kExitCodeUsage;
	}

	try
	{
		std::string cookedRoot;
		Environment::TryGetVariable("SPARKLE_SHADER_COOKED_ROOT", cookedRoot);
		SparkleTools::InitializeShowcasePaths(Filesystem::ResolveWorkspaceRootPath(), Strings::ToWide(cookedRoot));
		return CookShaders(settings) ? 0 : kExitCodeNoWork;
	}
	catch (const std::exception& error)
	{
		ToolConsole::Error(error.what());
		return kExitCodeCookFailure;
	}
}

int main()
{
	return SparkleTools::RunToolMain(RunShaderCompiler);
}
