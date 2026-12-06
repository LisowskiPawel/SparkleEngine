#include "PCH.h"
#include "Host/Application.h"

#include "Startup/ApplicationCommandLineCVars.h"
#include "Core/Public/Environment/EnvironmentVariables.h"
#include "RenderingSettings/EngineRenderingSettingsPersistence.h"

#include <Windows.h>
#include <cstdlib>
#include <exception>

Application::Application() = default;

Application::~Application() = default;

static void ConfigureProcessFromCommandLine()
{
	if (Environment::GetFlag("SPARKLE_SUPPRESS_CRASH_DIALOGS"))
	{
		SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX | SEM_NOOPENFILEERRORBOX);
		_set_abort_behavior(0, _WRITE_ABORT_MSG | _CALL_REPORTFAULT);
	}

	EngineRenderingSettingsPersistence::Apply();
#if !SPARKLE_BUILD_SHIPPING
	ApplicationCommandLineCVars::Apply();
#endif
}

int Application::Launch(const char* failureTitle)
{
	try
	{
		ConfigureProcessFromCommandLine();
		Run();
		return 0;
	}
	catch (const std::exception& error)
	{
		MessageBoxA(nullptr, error.what(), failureTitle, MB_OK | MB_ICONERROR);
		return 1;
	}
}

void Application::Run()
{
	try
	{
		Initialize();
		while (Tick())
		{
		}
	}
	catch (...)
	{
		Shutdown();
		throw;
	}

	Shutdown();
}
