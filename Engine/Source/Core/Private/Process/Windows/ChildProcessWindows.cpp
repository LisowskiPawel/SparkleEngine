// Runs one child process under supervision, from launch until its process tree is settled.

#include "Process/Windows/ChildProcessWindows.h"

#include <exception>

namespace Process
{
	int ReadChildExitCode(const WindowsOwnedProcess& child)
	{
		DWORD code = 0;
		const auto processHandle = child.Process.get();
		Windows::Require(GetExitCodeProcess(processHandle, &code) != FALSE, "Failed to read the child exit code");
		const int childExitCode = static_cast<int>(code);
		return childExitCode;
	}

	static void SuperviseChildProcess(const ChildProcessRequest& request, WindowsOwnedProcess& child, ChildProcessResult& result)
	{
		const Windows::Handle cancel(CreateEventW(nullptr, TRUE, FALSE, nullptr));
		Windows::Require(cancel != nullptr, "Failed to create the child cancellation event");
		const std::stop_callback wake(request.Cancellation, [event = cancel.get()]() noexcept { SetEvent(event); });

		const bool bHasReadinessValue = static_cast<bool>(request.ReadinessValue);
		if (bHasReadinessValue)
		{
			const auto cancelHandle = cancel.get();
			RunWindowsChildProcessUntilReady(request, cancelHandle, child, result);
		}
		else
		{
			const auto cancelHandle = cancel.get();
			RunWindowsChildProcessToExit(request, cancelHandle, child, result);
		}
	}

	static void SettleChildProcess(const WindowsOwnedProcess& child, ChildProcessResult& result)
	{
		const bool bChildOwned = child.Process && child.Job;
		const DWORD error = bChildOwned ? TerminateProcessTree(child) : ERROR_SUCCESS;
		const bool bOperationFailed = error != ERROR_SUCCESS;
		if (bOperationFailed)
		{
			result.FailureReason += result.FailureReason.empty() ? "" : " ";
			result.FailureReason += "Failed to settle the child process tree: " + Windows::DescribeError(error);
		}
	}

	ChildProcessResult RunChildProcess(const ChildProcessRequest& request)
	{
		ChildProcessResult result{.bCancelled = request.Cancellation.stop_requested()};
		if (result.bCancelled)
		{
			return result;
		}

		WindowsOwnedProcess child;
		try
		{
			SuperviseChildProcess(request, child, result);
		}
		catch (const std::exception& error)
		{
			result.FailureReason = error.what();
		}

		SettleChildProcess(child, result);
		return result;
	}

	bool ChildProcessResult::Succeeded() const noexcept
	{
		const bool bCompleted = bReady || ExitCode == 0;
		const bool bAccepted = ProcessId != 0 && !bCancelled;
		const bool bSucceeded = bCompleted && FailureReason.empty();
		const bool bIsSucceeded = bAccepted && bSucceeded;
		return bIsSucceeded;
	}
}
