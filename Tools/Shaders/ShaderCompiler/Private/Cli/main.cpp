// The shader cook tool's entry point: maps one invocation to a cook and its outcome to an exit code.

#include "Cli/ShaderCookOptions.h"
#include "Cooking/CookShaders.h"
#include "Cooking/ShaderCookSettings.h"
#include "ToolSupport/Public/ToolConsole.h"

#include <exception>

static constexpr int kExitCodeNoWork = 2;
static constexpr int kExitCodeCookFailure = 6;

int main(int argc, char** argv)
{
	ShaderCookSettings settings;
	if (const std::optional<int> exitCode = ParseShaderCookOptions(argc, argv, settings))
	{
		return *exitCode;
	}

	try
	{
		InitializeShaderCookPaths();
		return CookShaders(settings) ? 0 : kExitCodeNoWork;
	}
	catch (const std::exception& error)
	{
		ToolConsole::Error(error.what());
		return kExitCodeCookFailure;
	}
}
