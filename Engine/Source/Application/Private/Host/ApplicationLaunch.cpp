// Prepares the process, applies saved and command-line settings, and reports a failed run to the user.

#include "Host/ApplicationLaunch.h"

#include "Core/Public/Environment/EnvironmentVariables.h"
#include "Core/Public/Threading/ThreadOwnership.h"
#include "Host/ApplicationGraphicsLaunch.h"
#include "Host/UserConsoleVariables.h"

#include <Windows.h>
#include <cstdlib>
#include <exception>

// Automated runs must fail with an exit code instead of waiting on a system dialog.
static void SuppressCrashDialogs() noexcept
{
	SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX | SEM_NOOPENFILEERRORBOX);
	_set_abort_behavior(0, _WRITE_ABORT_MSG | _CALL_REPORTFAULT);
}

int LaunchApplication(const wchar_t* threadRole, const char* failureTitle, const ApplicationRun& run)
{
	try
	{
		Threading::SetCurrentThreadRole(threadRole);
		if (Environment::GetFlag("SPARKLE_SUPPRESS_CRASH_DIALOGS"))
		{
			SuppressCrashDialogs();
		}

		// Command-line overrides are parsed after the saved settings, so they win.
		LoadUserConsoleVariables();
		const RendererGraphicsLaunch graphics = ResolveApplicationGraphicsLaunch();

		run(graphics);
		return 0;
	}
	catch (const std::exception& error)
	{
		MessageBoxA(nullptr, error.what(), failureTitle, MB_OK | MB_ICONERROR);
		return 1;
	}
}
