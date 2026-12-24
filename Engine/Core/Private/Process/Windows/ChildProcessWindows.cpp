#include "Process/Windows/ChildProcessWindows.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Strings/StringUtils.h"

#include <exception>
#include <memory>

namespace Process
{
	static std::string DescribeWindowsError(DWORD error)
	{
		wchar_t* buffer = nullptr;
		const DWORD flags = FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS;
		const DWORD length = FormatMessageW(flags, nullptr, error, 0, reinterpret_cast<wchar_t*>(&buffer), 0, nullptr);
		const std::unique_ptr<wchar_t, decltype(&LocalFree)> message(buffer, &LocalFree);
		if (length == 0)
		{
			return "Windows error " + std::to_string(error);
		}
		const std::wstring_view text(message.get(), length);
		return Strings::ToNarrow(text.substr(0, text.find_last_not_of(L" \r\n\t") + 1));
	}

	[[noreturn]] void ThrowWindowsProcessError(const char* operation, DWORD error)
	{
		throw Diagnostics::Error(std::string(operation) + ": " + DescribeWindowsError(error));
	}

	void RequireWindowsProcessOperation(bool bSucceeded, const char* operation)
	{
		if (!bSucceeded)
		{
			ThrowWindowsProcessError(operation);
		}
	}

	static int ReadChildExitCode(HANDLE child)
	{
		DWORD code = 0;
		RequireWindowsProcessOperation(GetExitCodeProcess(child, &code) != FALSE, "Failed to read the child exit code");
		return static_cast<int>(code);
	}

	static void ReleaseReadyChild(WindowsOwnedProcess& child, ChildProcessResult& result)
	{
		const DWORD processState = WaitForSingleObject(child.Process.get(), 0);
		if (processState == WAIT_OBJECT_0)
		{
			result.ExitCode = ReadChildExitCode(child.Process.get());
			result.FailureReason = "Child process exited during readiness verification.";
			return;
		}
		RequireWindowsProcessOperation(processState == WAIT_TIMEOUT, "Failed to verify child readiness");
		JOBOBJECT_EXTENDED_LIMIT_INFORMATION limits{};
		JOBOBJECT_ASSOCIATE_COMPLETION_PORT port{};
		const bool bJobReleased = SetInformationJobObject(child.Job.get(), JobObjectExtendedLimitInformation, &limits, sizeof(limits)) != FALSE;
		const bool bPortReleased = bJobReleased && SetInformationJobObject(child.Job.get(), JobObjectAssociateCompletionPortInformation, &port, sizeof(port)) != FALSE;
		RequireWindowsProcessOperation(bPortReleased, "Failed to transfer ready child ownership");
		child.Job.reset();
		result.bReady = true;
		result.bTreeSettled = false;
		result.ExitCode = 0;
	}

	void WaitForWindowsChild(const ChildProcessRequest& request, HANDLE cancel, HANDLE ready, WindowsOwnedProcess& child, ChildProcessResult& result)
	{
		const HANDLE waits[]{child.Process.get(), cancel, ready};
		const DWORD state = result.bCancelled ? WAIT_OBJECT_0 + 1 : WaitForMultipleObjects(ready ? 3 : 2, waits, FALSE, INFINITE);
		const bool bCancelledBeforeReadiness = ready && request.Cancellation.stop_requested();
		if (state == WAIT_OBJECT_0 + 1 || bCancelledBeforeReadiness)
		{
			result.bCancelled = true;
			if (!ready && TerminateOwnedWindowsProcess(child))
			{
				result.ExitCode = ReadChildExitCode(child.Process.get());
			}
			return;
		}
		if (state == WAIT_OBJECT_0)
		{
			result.ExitCode = ReadChildExitCode(child.Process.get());
			if (ready)
			{
				result.FailureReason = "Child process exited before reporting application readiness.";
			}
			return;
		}
		const bool bReadinessSignaled = ready && state == WAIT_OBJECT_0 + 2;
		RequireWindowsProcessOperation(bReadinessSignaled, "Failed while waiting for the child process");
		ReleaseReadyChild(child, result);
	}

	static void SuperviseChildProcess(const ChildProcessRequest& request, WindowsOwnedProcess& child, ChildProcessResult& result)
	{
		const Windows::Handle cancel(CreateEventW(nullptr, TRUE, FALSE, nullptr));
		RequireWindowsProcessOperation(static_cast<bool>(cancel), "Failed to create the child cancellation event");
		const std::stop_callback wake(request.Cancellation, [event = cancel.get()]() noexcept { SetEvent(event); });
		if (request.ReadinessValue)
		{
			RunWindowsChildProcessUntilReady(request, cancel.get(), child, result);
		}
		else
		{
			RunWindowsChildProcessToExit(request, cancel.get(), child, result);
		}
	}

	static void SettleChildProcess(WindowsOwnedProcess& child, ChildProcessResult& result)
	{
		const bool bChildOwned = child.Process && child.Job;
		if (bChildOwned && !TerminateOwnedWindowsProcess(child))
		{
			result.bTreeSettled = false;
			if (!result.FailureReason.empty())
			{
				result.FailureReason += " ";
			}
			result.FailureReason += "Failed to settle the child process tree: " + DescribeWindowsError(child.TerminationError);
		}
	}

	ChildProcessResult RunChildProcess(const ChildProcessRequest& request)
	{
		ChildProcessResult result;
		if (request.ExecutablePath.empty())
		{
			result.FailureReason = "Child process executable path is empty.";
			return result;
		}
		if (request.Cancellation.stop_requested())
		{
			result.bCancelled = true;
			return result;
		}
		const bool bCaptureRequested = !request.LogPath.empty() || request.OutputCallback;
		if (request.ReadinessValue && bCaptureRequested)
		{
			result.FailureReason = "Child output capture requires supervision through exit.";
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
		catch (...)
		{
			result.FailureReason = "Child process supervision failed.";
		}

		SettleChildProcess(child, result);
		return result;
	}

	bool ChildProcessResult::Succeeded() const noexcept
	{
		const bool bCompleted = bReady || ExitCode == 0;
		const bool bAccepted = ProcessId != 0 && !bCancelled;
		const bool bSucceeded = bCompleted && FailureReason.empty();
		return bAccepted && bSucceeded;
	}
}
