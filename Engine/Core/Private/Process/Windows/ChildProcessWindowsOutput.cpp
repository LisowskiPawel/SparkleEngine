#include "Process/Windows/ChildProcessWindows.h"

#include "Core/Public/Diagnostics/Error.h"

#include <array>
#include <atomic>
#include <fstream>
#include <optional>
#include <span>

namespace Process
{
	static void CreateChildOutputPipe(Windows::Handle& reader, Windows::Handle& writer)
	{
		static std::atomic_uint64_t nextPipeIdentity{1};
		const auto identity = nextPipeIdentity.fetch_add(1, std::memory_order_relaxed);
		const std::wstring name = L"\\\\.\\pipe\\Sparkle.ChildProcess." + std::to_wstring(GetCurrentProcessId()) + L"." + std::to_wstring(identity);
		reader.reset(CreateNamedPipeW(name.c_str(), PIPE_ACCESS_INBOUND | FILE_FLAG_OVERLAPPED, PIPE_REJECT_REMOTE_CLIENTS, 1, 64 * 1024, 64 * 1024, 0, nullptr));
		if (!reader)
		{
			ThrowWindowsProcessError("Failed to create the child output pipe");
		}
		SECURITY_ATTRIBUTES inheritable{sizeof(SECURITY_ATTRIBUTES), nullptr, TRUE};
		writer.reset(CreateFileW(name.c_str(), GENERIC_WRITE, 0, &inheritable, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr));
		if (!writer)
		{
			ThrowWindowsProcessError("Failed to open the child output pipe");
		}
	}

	static std::optional<DWORD> ReadChildPipe(HANDLE pipe, HANDLE event, HANDLE cancel, WindowsOwnedProcess& child, ChildProcessResult& result, std::span<char> buffer)
	{
		OVERLAPPED read{};
		read.hEvent = event;
		DWORD count = 0;
		if (ReadFile(pipe, buffer.data(), static_cast<DWORD>(buffer.size()), &count, &read))
		{
			return count;
		}
		DWORD error = GetLastError();
		if (error == ERROR_IO_PENDING)
		{
			if (!result.bCancelled)
			{
				const HANDLE waits[]{cancel, event};
				const DWORD status = WaitForMultipleObjects(2, waits, FALSE, INFINITE);
				if (status == WAIT_OBJECT_0)
				{
					result.bCancelled = true;
					if (!TerminateOwnedWindowsProcess(child))
					{
						CancelIoEx(pipe, &read);
						GetOverlappedResult(pipe, &read, &count, TRUE);
						return {};
					}
				}
				else if (status != WAIT_OBJECT_0 + 1)
				{
					const DWORD waitError = GetLastError();
					CancelIoEx(pipe, &read);
					GetOverlappedResult(pipe, &read, &count, TRUE);
					ThrowWindowsProcessError("Failed while waiting for child output", waitError);
				}
			}
			if (GetOverlappedResult(pipe, &read, &count, TRUE))
			{
				return count;
			}
			error = GetLastError();
		}
		if (error != ERROR_BROKEN_PIPE)
		{
			ThrowWindowsProcessError("Failed to read child output", error);
		}
		return {};
	}

	static void DrainChildOutput(const ChildProcessRequest& request, HANDLE pipe, HANDLE cancel, WindowsOwnedProcess& child, std::ofstream& log, ChildProcessResult& result)
	{
		const Windows::Handle event(CreateEventW(nullptr, TRUE, FALSE, nullptr));
		if (!event)
		{
			ThrowWindowsProcessError("Failed to create the child output event");
		}
		std::array<char, 4096> buffer{};
		for (;;)
		{
			const bool bStopRequested = !result.bCancelled && request.Cancellation.stop_requested();
			if (bStopRequested)
			{
				result.bCancelled = true;
				if (!TerminateOwnedWindowsProcess(child))
				{
					return;
				}
			}
			const auto count = ReadChildPipe(pipe, event.get(), cancel, child, result, buffer);
			if (!count)
			{
				return;
			}
			CaptureChildOutput(request, result, std::string_view(buffer.data(), *count));
			if (log.is_open() && !log.write(buffer.data(), *count))
			{
				throw Diagnostics::Error("Failed to write child process log.");
			}
		}
	}

	void RunWindowsChildProcessToExit(const ChildProcessRequest& request, HANDLE cancel, WindowsOwnedProcess& child, ChildProcessResult& result)
	{
		Windows::Handle reader;
		Windows::Handle writer;
		CreateChildOutputPipe(reader, writer);
		std::ofstream log;
		if (!request.LogPath.empty())
		{
			log.exceptions(std::ios::failbit | std::ios::badbit);
			log.open(request.LogPath, std::ios::binary | std::ios::trunc);
		}
		LaunchOwnedWindowsProcess(request, request.Environment, writer.get(), child, result);
		writer.reset();
		DrainChildOutput(request, reader.get(), cancel, child, log, result);
		if (log.is_open())
		{
			log.close();
		}
		if (!result.bCancelled)
		{
			const HANDLE waits[]{child.Process.get(), cancel};
			const DWORD status = WaitForMultipleObjects(2, waits, FALSE, INFINITE);
			if (status == WAIT_OBJECT_0 + 1)
			{
				result.bCancelled = true;
				TerminateOwnedWindowsProcess(child);
			}
			else if (status != WAIT_OBJECT_0)
			{
				ThrowWindowsProcessError("Failed while waiting for the child to exit");
			}
		}
		const bool bExitObserved = !result.bCancelled || child.TerminationError == ERROR_SUCCESS;
		if (bExitObserved)
		{
			result.ExitCode = ReadChildExitCode(child.Process.get());
		}
	}
}
