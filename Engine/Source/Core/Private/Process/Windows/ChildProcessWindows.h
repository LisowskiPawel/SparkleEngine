// Declares the job-owned Windows child process and the steps that launch, supervise and terminate it.

#pragma once

#include "Core/Public/Process/ChildProcess.h"
#include "Windows/WindowsError.h"

namespace Process
{
	struct WindowsOwnedProcess final
	{
		Windows::Handle Process;
		Windows::Handle Job;
		Windows::Handle JobCompletion;
		DWORD TerminationError = ERROR_IO_PENDING;
	};

	Windows::Handle OpenInheritableNullDevice(DWORD access);
	void LaunchOwnedWindowsProcess(const ChildProcessRequest& request, const std::vector<EnvironmentOverride>& environment, HANDLE output, WindowsOwnedProcess& child, ChildProcessResult& result);
	bool TerminateOwnedWindowsProcess(WindowsOwnedProcess& child) noexcept;
	int ReadChildExitCode(const WindowsOwnedProcess& child);
	void RunWindowsChildProcessUntilReady(const ChildProcessRequest& request, HANDLE cancel, WindowsOwnedProcess& child, ChildProcessResult& result);
	void RunWindowsChildProcessToExit(const ChildProcessRequest& request, HANDLE cancel, WindowsOwnedProcess& child, ChildProcessResult& result);
}
