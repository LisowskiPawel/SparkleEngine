#include "Process/Windows/ChildProcessWindows.h"

#include <boost/system/error_code.hpp>
#include <system_error>

namespace Process
{
	HANDLE WindowsProcessHandleTraits::make_default() noexcept
	{
		return nullptr;
	}

	bool WindowsProcessHandleTraits::is_allocated(HANDLE handle) noexcept
	{
		return handle != nullptr && handle != INVALID_HANDLE_VALUE;
	}

	void WindowsProcessHandleTraits::operator()(HANDLE handle) const noexcept
	{
		CloseHandle(handle);
	}

	std::string FormatWindowsProcessError(DWORD code)
	{
		return boost::system::system_category().message(static_cast<int>(code));
	}

	void CaptureChildOutput(const ChildProcessRequest& request, ChildProcessResult& result, std::string_view output)
	{
		result.CapturedOutput.append(output);
		if (request.OutputCallback)
		{
			request.OutputCallback(output);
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
		const auto logDirectory = request.LogPath.parent_path();
		if (!logDirectory.empty())
		{
			std::error_code error;
			std::filesystem::create_directories(logDirectory, error);
			if (error)
			{
				result.FailureReason = "Failed to create the child process log directory: " + error.message();
				return result;
			}
		}
		if (request.ReadinessValue)
		{
			RunWindowsChildProcessUntilReady(request, result);
		}
		else
		{
			RunWindowsChildProcessToExit(request, result);
		}
		return result;
	}
}
