// The stages of a supervised child process run on Windows and the ownership they share.

#pragma once

#include "Core/Public/Process/ChildProcess.h"
#include "Windows/WindowsError.h"

namespace Process
{
	struct WindowsOwnedProcess final
	{
		Windows::Handle Process;
		Windows::Handle Job;
	};

	Windows::Handle OpenInheritableNullDevice(DWORD access);
	void LaunchOwnedWindowsProcess(const ChildProcessRequest& request, const std::vector<EnvironmentOverride>& overrides, HANDLE output, WindowsOwnedProcess& child, ChildProcessResult& result);
	DWORD TerminateProcessTree(const WindowsOwnedProcess& child) noexcept;
	int ReadChildExitCode(const WindowsOwnedProcess& child);

	void RunWindowsChildProcessUntilReady(const ChildProcessRequest& request, HANDLE cancel, WindowsOwnedProcess& child, ChildProcessResult& result);
	void RunWindowsChildProcessToExit(const ChildProcessRequest& request, HANDLE cancel, WindowsOwnedProcess& child, ChildProcessResult& result);
}
