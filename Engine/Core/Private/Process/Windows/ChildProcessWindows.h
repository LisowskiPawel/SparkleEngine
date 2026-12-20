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
	int ReadChildExitCode(HANDLE child);
	void CaptureChildOutput(const ChildProcessRequest& request, ChildProcessResult& result, std::string_view output);
	void RunWindowsChildProcessUntilReady(const ChildProcessRequest& request, HANDLE cancel, WindowsOwnedProcess& child, ChildProcessResult& result);
	void RunWindowsChildProcessToExit(const ChildProcessRequest& request, HANDLE cancel, WindowsOwnedProcess& child, ChildProcessResult& result);
}
