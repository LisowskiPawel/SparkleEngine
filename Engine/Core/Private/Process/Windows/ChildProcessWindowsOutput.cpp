#include "Process/Windows/ChildProcessWindows.h"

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
		reader = Windows::OwnHandle(CreateNamedPipeW(name.c_str(), PIPE_ACCESS_INBOUND | FILE_FLAG_OVERLAPPED, PIPE_REJECT_REMOTE_CLIENTS, 1, 64 * 1024, 64 * 1024, 0, nullptr));
		RequireWindowsProcessOperation(static_cast<bool>(reader), "Failed to create the child output pipe");
		SECURITY_ATTRIBUTES inheritable{sizeof(SECURITY_ATTRIBUTES), nullptr, TRUE};
		writer = Windows::OwnHandle(CreateFileW(name.c_str(), GENERIC_WRITE, 0, &inheritable, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr));
		RequireWindowsProcessOperation(static_cast<bool>(writer), "Failed to open the child output pipe");
	}

	static std::optional<DWORD> ReadChildPipe(HANDLE pipe, std::stop_token stop, std::span<char> buffer)
	{
		// This reader owns the only outstanding operation on the pipe handle.
		OVERLAPPED read{};
		DWORD count = 0;
		if (ReadFile(pipe, buffer.data(), static_cast<DWORD>(buffer.size()), &count, &read))
		{
			return count;
		}
		DWORD error = GetLastError();
		if (error == ERROR_IO_PENDING)
		{
			const std::stop_callback interrupt(stop, [&]() noexcept { CancelIoEx(pipe, &read); });
			if (GetOverlappedResult(pipe, &read, &count, TRUE))
			{
				return count;
			}
			error = GetLastError();
		}
		const bool bReadInterrupted = error == ERROR_OPERATION_ABORTED && stop.stop_requested();
		if (error != ERROR_BROKEN_PIPE && !bReadInterrupted)
		{
			ThrowWindowsProcessError("Failed to read child output", error);
		}
		return {};
	}

	static void DrainChildOutput(const ChildProcessRequest& request, HANDLE pipe, WindowsOwnedProcess& child, std::ofstream& log, ChildProcessResult& result)
	{
		auto stop = request.Cancellation;
		std::array<char, 4096> buffer{};
		for (;;)
		{
			if (stop.stop_requested())
			{
				result.bCancelled = true;
				stop = {};
				if (!TerminateOwnedWindowsProcess(child))
				{
					return;
				}
			}
			const auto count = ReadChildPipe(pipe, stop, buffer);
			if (!count)
			{
				if (stop.stop_requested())
				{
					continue;
				}
				return;
			}
			CaptureChildOutput(request, result, std::string_view(buffer.data(), *count));
			if (log.is_open())
			{
				log.write(buffer.data(), *count);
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
		DrainChildOutput(request, reader.get(), child, log, result);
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
