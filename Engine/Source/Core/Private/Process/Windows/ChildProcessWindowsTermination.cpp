// Ends a child's process tree and confirms that nothing it started is still running.

#include "Process/Windows/ChildProcessWindows.h"

namespace Process
{
	static constexpr ULONGLONG TerminationTimeoutMilliseconds = 5'000;
	static constexpr DWORD TerminationPollMilliseconds = 5;

	DWORD TerminateProcessTree(const WindowsOwnedProcess& child) noexcept
	{
		const auto jobHandle = child.Job.get();
		const bool bTerminateJobObject = TerminateJobObject(jobHandle, 1);
		if (!bTerminateJobObject)
		{
			auto terminateProcessTree = GetLastError();
			return terminateProcessTree;
		}

		// Termination is asynchronous: the job counts a process until it has exited.
		const ULONGLONG deadline = GetTickCount64() + TerminationTimeoutMilliseconds;
		for (;;)
		{
			JOBOBJECT_BASIC_ACCOUNTING_INFORMATION accounting{};
			const auto jobHandle = child.Job.get();
			const bool bQueriedAccounting = QueryInformationJobObject(jobHandle, JobObjectBasicAccountingInformation, &accounting, sizeof(accounting), nullptr);
			if (!bQueriedAccounting)
			{
				auto terminateProcessTree = GetLastError();
				return terminateProcessTree;
			}

			const bool bMissingActiveProcesses = accounting.ActiveProcesses == 0;
			if (bMissingActiveProcesses)
			{
				return ERROR_SUCCESS;
			}

			const bool bGetTickCount64AtOrAboveLimit = GetTickCount64() >= deadline;
			if (bGetTickCount64AtOrAboveLimit)
			{
				return ERROR_TIMEOUT;
			}

			Sleep(TerminationPollMilliseconds);
		}
	}
}
