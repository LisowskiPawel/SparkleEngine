// The shader cook tool's entry point: maps one invocation to a cook and its outcome to an exit code.

#include "Cli/ShaderCookOptions.h"
#include "Cooking/CookShaders.h"
#include "Cooking/ShaderCookSettings.h"
#include "CookExecution/Public/CookConsole.h"

#include <exception>

static constexpr int kExitCodeNoWork = 2;
static constexpr int kExitCodeCookFailure = 6;

int main(int argc, char** argv)
{
	ShaderCookSettings settings;
	{
		const std::optional<int> exitCode = ParseShaderCookOptions(argc, argv, settings);
		const bool bHasExitCode = static_cast<bool>(exitCode);
		if (bHasExitCode)
		{
			return *exitCode;
		}
	}

	try
	{
		InitializeShaderCookPaths();
		const auto resolvedMain = CookShaders(settings) ? 0 : kExitCodeNoWork;
		return resolvedMain;
	}
	catch (const std::exception& error)
	{
		const char* reason = error.what();
		CookConsole::Error(reason);
		return kExitCodeCookFailure;
	}
}
