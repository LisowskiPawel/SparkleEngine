#pragma once

#include "Process/ChildProcess.h"

#include "Windows/WindowsHandle.h"

#include <string>
#include <string_view>
#include <vector>
#include <boost/asio/io_context.hpp>
#include <boost/process/v2/process.hpp>

namespace Process
{
	struct WindowsOwnedProcess final
	{
		boost::asio::io_context Context;
		boost::process::v2::basic_process<boost::asio::io_context::executor_type> Process{Context.get_executor()};
		Windows::Handle Job;
		Windows::Handle JobCompletion;
		DWORD TerminationError = ERROR_IO_PENDING;
	};

	std::string FormatWindowsProcessError(DWORD code);
	Windows::Handle CreateChildCancellationEvent(ChildProcessResult& result);
	void TerminateOwnedWindowsProcess(WindowsOwnedProcess& process) noexcept;
	void AppendWindowsProcessTerminationFailure(const WindowsOwnedProcess& process, ChildProcessResult& result);
	bool LaunchOwnedWindowsProcess(
	    const ChildProcessRequest& request,
	    const std::vector<EnvironmentOverride>& environmentOverrides,
	    HANDLE outputHandle,
	    ChildProcessResult& result,
	    WindowsOwnedProcess& outProcess);
	void CaptureChildOutput(const ChildProcessRequest& request, ChildProcessResult& result, std::string_view output);
	void RunWindowsChildProcessUntilReady(const ChildProcessRequest& request, WindowsOwnedProcess& child, ChildProcessResult& result);
	void RunWindowsChildProcessToExit(const ChildProcessRequest& request, WindowsOwnedProcess& child, ChildProcessResult& result);
}
