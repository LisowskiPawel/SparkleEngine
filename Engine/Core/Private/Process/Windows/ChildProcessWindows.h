#pragma once

#include "Process/ChildProcess.h"
#include "Windows/WindowsHandle.h"

namespace Process
{
	struct WindowsOwnedProcess final
	{
		Windows::Handle Process;
		Windows::Handle Job;
		Windows::Handle JobCompletion;
		DWORD TerminationError = ERROR_IO_PENDING;
	};

	[[noreturn]] void ThrowWindowsProcessError(const char* operation, DWORD error = GetLastError());
	void RequireWindowsProcessOperation(bool bSucceeded, const char* operation);
	void LaunchOwnedWindowsProcess(const ChildProcessRequest& request, const std::vector<EnvironmentOverride>& environment, HANDLE output, WindowsOwnedProcess& child, ChildProcessResult& result);
	bool TerminateOwnedWindowsProcess(WindowsOwnedProcess& child) noexcept;
	void WaitForWindowsChild(const ChildProcessRequest& request, HANDLE cancel, HANDLE ready, WindowsOwnedProcess& child, ChildProcessResult& result);
	void RunWindowsChildProcessUntilReady(const ChildProcessRequest& request, HANDLE cancel, WindowsOwnedProcess& child, ChildProcessResult& result);
	void RunWindowsChildProcessToExit(const ChildProcessRequest& request, HANDLE cancel, WindowsOwnedProcess& child, ChildProcessResult& result);
}
