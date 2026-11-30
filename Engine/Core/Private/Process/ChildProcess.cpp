#include "PCH.h"

#include "Process/ChildProcess.h"

#include "Process/Windows/ChildProcessWindows.h"

bool Process::ChildProcessResult::Succeeded() const noexcept
{
	const bool bCompleted = bReady || ExitCode == 0;
	const bool bAccepted = bLaunched && !bCancelled;
	return bAccepted && bCompleted && FailureReason.empty();
}

Process::ChildProcessResult Process::RunChildProcess(const ChildProcessRequest& request)
{
	return RunWindowsChildProcess(request);
}
