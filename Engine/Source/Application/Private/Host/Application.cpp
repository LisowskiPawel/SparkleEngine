#include "Host/Application.h"

#include "Core/Public/Environment/EnvironmentVariables.h"
#include "Core/Public/Threading/ThreadOwnership.h"
#include "Host/EngineRenderingSettingsPersistence.h"
#include "Host/ApplicationGraphicsLaunch.h"

#include <Windows.h>
#include <cstdlib>
#include <exception>

int Application::Launch(const wchar_t* role, const char* failureTitle, const std::function<void(RendererGraphicsLaunch)>& run)
{
	try
	{
		Threading::SetCurrentThreadRole(role);
		if (Environment::GetFlag("SPARKLE_SUPPRESS_CRASH_DIALOGS"))
		{
			SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX | SEM_NOOPENFILEERRORBOX);
			_set_abort_behavior(0, _WRITE_ABORT_MSG | _CALL_REPORTFAULT);
		}

		EngineRenderingSettingsPersistence::Apply();
		const RendererGraphicsLaunch graphicsLaunch = ResolveApplicationGraphicsLaunch();
		run(graphicsLaunch);
		return 0;
	}
	catch (const std::exception& error)
	{
		MessageBoxA(nullptr, error.what(), failureTitle, MB_OK | MB_ICONERROR);
		return 1;
	}
}
