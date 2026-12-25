// Ends a child's process tree and confirms that nothing it started is still running.

#include "Process/Windows/ChildProcessWindows.h"

namespace Process
{
	static constexpr DWORD ProcessTerminationTimeoutMilliseconds = 5'000;

	static DWORD RemainingTerminationBudget(ULONGLONG deadline) noexcept
	{
		const ULONGLONG now = GetTickCount64();
		return now < deadline ? static_cast<DWORD>(deadline - now) : 0;
	}

	static DWORD WaitForProcessExit(HANDLE process, ULONGLONG deadline) noexcept
	{
		const DWORD budget = RemainingTerminationBudget(deadline);
		const DWORD state = WaitForSingleObject(process, budget);
		if (state == WAIT_OBJECT_0)
		{
			return ERROR_SUCCESS;
		}

		return state == WAIT_FAILED ? GetLastError() : ERROR_TIMEOUT;
	}

	static DWORD WaitForJobMember(DWORD processId, ULONGLONG deadline) noexcept
	{
		const Windows::Handle process(OpenProcess(SYNCHRONIZE, FALSE, processId));
		if (!process)
		{
			const DWORD error = GetLastError();
			return error == ERROR_INVALID_PARAMETER ? ERROR_SUCCESS : error;
		}

		// A recycled PID can cause a conservative timeout. Its previous process object is already gone.
		return WaitForProcessExit(process.get(), deadline);
	}

	static DWORD WaitForJobExit(const WindowsOwnedProcess& child, ULONGLONG deadline) noexcept
	{
		ULONG settledProcesses = 1;
		const DWORD rootId = GetProcessId(child.Process.get());
		for (;;)
		{
			JOBOBJECT_BASIC_ACCOUNTING_INFORMATION accounting{};
			if (!QueryInformationJobObject(child.Job.get(), JobObjectBasicAccountingInformation, &accounting, sizeof(accounting), nullptr))
			{
				return GetLastError();
			}

			// Job accounting can reach zero before a process object signals. Require a wait for each admission.
			const bool bJobEmpty = accounting.ActiveProcesses == 0;
			const bool bAllProcessesSettled = accounting.TotalProcesses == settledProcesses;
			if (bJobEmpty && bAllProcessesSettled)
			{
				return ERROR_SUCCESS;
			}

			const DWORD budget = RemainingTerminationBudget(deadline);
			if (budget == 0)
			{
				return ERROR_TIMEOUT;
			}

			DWORD message = 0;
			ULONG_PTR key = 0;
			OVERLAPPED* data = nullptr;
			if (!GetQueuedCompletionStatus(child.JobCompletion.get(), &message, &key, &data, budget))
			{
				const DWORD error = GetLastError();
				return error == WAIT_TIMEOUT ? ERROR_TIMEOUT : error;
			}
			if (message != JOB_OBJECT_MSG_NEW_PROCESS)
			{
				continue;
			}

			const auto processId = static_cast<DWORD>(reinterpret_cast<ULONG_PTR>(data));
			if (processId == rootId)
			{
				continue;
			}

			const DWORD status = WaitForJobMember(processId, deadline);
			if (status != ERROR_SUCCESS)
			{
				return status;
			}

			++settledProcesses;
		}
	}

	static DWORD SettleWindowsProcessTree(const WindowsOwnedProcess& child) noexcept
	{
		const ULONGLONG deadline = GetTickCount64() + ProcessTerminationTimeoutMilliseconds;
		if (!TerminateJobObject(child.Job.get(), 1))
		{
			return GetLastError();
		}

		const DWORD rootExit = WaitForProcessExit(child.Process.get(), deadline);
		return rootExit == ERROR_SUCCESS ? WaitForJobExit(child, deadline) : rootExit;
	}

	bool TerminateOwnedWindowsProcess(WindowsOwnedProcess& child) noexcept
	{
		if (child.TerminationError == ERROR_IO_PENDING)
		{
			child.TerminationError = SettleWindowsProcessTree(child);
		}

		return child.TerminationError == ERROR_SUCCESS;
	}
}
