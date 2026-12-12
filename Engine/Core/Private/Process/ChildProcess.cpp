#include "PCH.h"

#include "Process/ChildProcess.h"

bool Process::ChildProcessResult::Succeeded() const noexcept
{
	const bool bCompleted = bReady || ExitCode == 0;
	const bool bAccepted = bLaunched && !bCancelled;
	const bool bCompletedSuccessfully = bCompleted && FailureReason.empty();
	return bAccepted && bCompletedSuccessfully;
}
