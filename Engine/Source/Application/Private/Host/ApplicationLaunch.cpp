// The launch sequence every product shares, from process setup to the product's run function, including failure reporting.

#include "Host/ApplicationLaunch.h"

#include "Core/Public/Diagnostics/Logger.h"
#include "Core/Public/Environment/EnvironmentVariables.h"
#include "Core/Public/Threading/ThreadOwnership.h"
#include "Host/ApplicationCommandLine.h"
#include "Host/UserConsoleVariables.h"

#include <Windows.h>
#include <cstdlib>
#include <exception>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(LogApplicationLaunch, "Application.Launch");

// Automated runs must fail with an exit code instead of waiting on a dialog.
static bool AreDialogsSuppressed() noexcept
{
	const bool bDialogsSuppressed = Environment::GetFlag("SPARKLE_SUPPRESS_CRASH_DIALOGS");
	return bDialogsSuppressed;
}

static void SuppressCrashDialogs() noexcept
{
	SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX | SEM_NOOPENFILEERRORBOX);
	_set_abort_behavior(0, _WRITE_ABORT_MSG | _CALL_REPORTFAULT);
}

static void ReportFailure(const char* title, const std::exception& failure) noexcept
{
	SPDLOG_LOGGER_CRITICAL(LogApplicationLaunch, "{}. {}", title, failure.what());

	const bool bAreDialogsSuppressed = AreDialogsSuppressed();
	if (!bAreDialogsSuppressed)
	{
		const char* reason = failure.what();
		MessageBoxA(nullptr, reason, title, MB_OK | MB_ICONERROR);
	}
}

int LaunchApplication(const wchar_t* threadRole, const char* failureTitle, const ApplicationRun& run)
{
	try
	{
		Threading::SetCurrentThreadRole(threadRole);

		const bool bAreDialogsSuppressed = AreDialogsSuppressed();
		if (bAreDialogsSuppressed)
		{
			SuppressCrashDialogs();
		}

		// The command line is applied after the saved settings, so its overrides win.
		LoadUserConsoleVariables();
		const RendererGraphicsLaunch graphics = ApplyApplicationCommandLine();

		run(graphics);
		return 0;
	}
	catch (const std::exception& error)
	{
		ReportFailure(failureTitle, error);
		return 1;
	}
}
