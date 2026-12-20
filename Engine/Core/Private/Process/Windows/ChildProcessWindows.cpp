#include "Process/Windows/ChildProcessWindows.h"

#include "Core/Public/Diagnostics/Error.h"

#include <boost/system/error_code.hpp>
#include <exception>

namespace Process
{
	[[noreturn]] void ThrowWindowsProcessError(const char* operation, DWORD error)
	{
		throw Diagnostics::Error(std::string(operation) + ": " + boost::system::system_category().message(static_cast<int>(error)));
	}

	void RequireWindowsProcessOperation(bool bSucceeded, const char* operation)
	{
		if (!bSucceeded)
		{
			ThrowWindowsProcessError(operation);
		}
	}

	int ReadChildExitCode(HANDLE child)
	{
		DWORD code = 0;
		RequireWindowsProcessOperation(GetExitCodeProcess(child, &code) != FALSE, "Failed to read the child exit code");
		return static_cast<int>(code);
	}

	void CaptureChildOutput(const ChildProcessRequest& request, ChildProcessResult& result, std::string_view output)
	{
		if (output.empty())
		{
			return;
		}
		result.CapturedOutput.append(output);
		if (request.OutputCallback)
		{
			request.OutputCallback(output);
		}
	}

	static void SuperviseChildProcess(const ChildProcessRequest& request, WindowsOwnedProcess& child, ChildProcessResult& result)
	{
		const auto logDirectory = request.LogPath.parent_path();
		if (!logDirectory.empty())
		{
			std::filesystem::create_directories(logDirectory);
		}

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
			result.FailureReason += "Failed to settle the child process tree: " + boost::system::system_category().message(static_cast<int>(child.TerminationError));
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
