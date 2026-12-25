// Supervises a child process to its exit while draining its output pipe to the caller and the log.

#include "Process/Windows/ChildProcessWindows.h"
#include "Core/Public/Files/BinaryFileWriter.h"

#include <array>
#include <atomic>
#include <optional>
#include <span>

namespace Process
{
	static void CreateChildOutputPipe(Windows::Handle& reader, Windows::Handle& writer)
	{
		static std::atomic_uint64_t nextPipeIdentity{1};
		const std::uint64_t identity = nextPipeIdentity.fetch_add(1, std::memory_order_relaxed);
		const std::wstring name = L"\\\\.\\pipe\\Sparkle.ChildProcess." + std::to_wstring(GetCurrentProcessId()) + L"." + std::to_wstring(identity);
		reader = Windows::OwnHandle(CreateNamedPipeW(name.c_str(), PIPE_ACCESS_INBOUND | FILE_FLAG_OVERLAPPED, PIPE_REJECT_REMOTE_CLIENTS, 1, 64 * 1024, 64 * 1024, 0, nullptr));
		Windows::Require(reader != nullptr, "Failed to create the child output pipe");

		SECURITY_ATTRIBUTES inheritable{sizeof(SECURITY_ATTRIBUTES), nullptr, TRUE};
		writer = Windows::OwnHandle(CreateFileW(name.c_str(), GENERIC_WRITE, 0, &inheritable, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr));
		Windows::Require(writer != nullptr, "Failed to open the child output pipe");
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
			Windows::ThrowError("Failed to read child output", error);
		}

		return {};
	}

	static void DrainChildOutput(const ChildProcessRequest& request, HANDLE pipe, WindowsOwnedProcess& child, Files::BinaryFileWriter* log, ChildProcessResult& result)
	{
		std::stop_token stop = request.Cancellation;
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

			const std::optional<DWORD> count = ReadChildPipe(pipe, stop, buffer);
			if (!count)
			{
				if (stop.stop_requested())
				{
					continue;
				}

				return;
			}

			const std::string_view output(buffer.data(), *count);
			result.CapturedOutput.append(output);
			if (request.OutputCallback && !output.empty())
			{
				request.OutputCallback(output);
			}
			if (log)
			{
				log->WriteBytes(output.data(), output.size());
			}
		}
	}

	void RunWindowsChildProcessToExit(const ChildProcessRequest& request, HANDLE cancel, WindowsOwnedProcess& child, ChildProcessResult& result)
	{
		Windows::Handle reader;
		Windows::Handle writer;
		CreateChildOutputPipe(reader, writer);
		std::optional<Files::BinaryFileWriter> log;
		if (!request.LogPath.empty())
		{
			log.emplace(request.LogPath);
		}

		LaunchOwnedWindowsProcess(request, request.Environment, writer.get(), child, result);
		writer.reset();
		DrainChildOutput(request, reader.get(), child, log ? &*log : nullptr, result);
		if (log)
		{
			log->Close();
		}

		const HANDLE waits[]{child.Process.get(), cancel};
		const DWORD state = WaitForMultipleObjects(2, waits, FALSE, INFINITE);
		Windows::Require(state != WAIT_FAILED, "Failed while waiting for the child process");
		result.bCancelled = result.bCancelled || state == WAIT_OBJECT_0 + 1;
		if (!result.bCancelled)
		{
			result.ExitCode = ReadChildExitCode(child);
		}
	}
}
