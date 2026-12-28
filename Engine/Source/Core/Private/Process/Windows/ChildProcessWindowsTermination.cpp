// Ends a child's process tree and confirms that nothing it started is still running.

#include "Process/Windows/ChildProcessWindows.h"

namespace Process
{
	static constexpr ULONGLONG TerminationTimeoutMilliseconds = 5'000;
	static constexpr DWORD TerminationPollMilliseconds = 5;

	DWORD TerminateProcessTree(const WindowsOwnedProcess& child) noexcept
	{
		if (!TerminateJobObject(child.Job.get(), 1))
		{
			return GetLastError();
		}

		// Termination is asynchronous: the job counts a process until it has exited.
		const ULONGLONG deadline = GetTickCount64() + TerminationTimeoutMilliseconds;
		for (;;)
		{
			JOBOBJECT_BASIC_ACCOUNTING_INFORMATION accounting{};
			if (!QueryInformationJobObject(child.Job.get(), JobObjectBasicAccountingInformation, &accounting, sizeof(accounting), nullptr))
			{
				return GetLastError();
			}
			if (accounting.ActiveProcesses == 0)
			{
				return ERROR_SUCCESS;
			}
			if (GetTickCount64() >= deadline)
			{
				return ERROR_TIMEOUT;
			}
			Sleep(TerminationPollMilliseconds);
		}
	}
}
