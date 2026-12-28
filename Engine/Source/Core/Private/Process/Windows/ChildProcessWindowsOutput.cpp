// Supervises a child process to its exit while collecting its output.

#include "Process/Windows/ChildProcessWindows.h"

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
		const auto currentProcessId = GetCurrentProcessId();
		const std::wstring name = L"\\\\.\\pipe\\Sparkle.ChildProcess." + std::to_wstring(currentProcessId) + L"." + std::to_wstring(identity);
		auto* const nameText = name.c_str();
		const auto pipeHandle = CreateNamedPipeW(nameText, PIPE_ACCESS_INBOUND | FILE_FLAG_OVERLAPPED, PIPE_REJECT_REMOTE_CLIENTS, 1, 64 * 1024, 64 * 1024, 0, nullptr);
		reader = Windows::OwnHandle(pipeHandle);
		Windows::Require(reader != nullptr, "Failed to create the child output pipe");

		SECURITY_ATTRIBUTES inheritable{sizeof(SECURITY_ATTRIBUTES), nullptr, TRUE};
		const auto writeHandle = CreateFileW(name.c_str(), GENERIC_WRITE, 0, &inheritable, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
		writer = Windows::OwnHandle(writeHandle);
		Windows::Require(writer != nullptr, "Failed to open the child output pipe");
	}

	static std::optional<DWORD> ReadChildPipe(HANDLE pipe, std::stop_token stop, std::span<char> buffer)
	{
		// This reader owns the only outstanding operation on the pipe handle.
		OVERLAPPED read{};
		DWORD count = 0;
		auto* const bufferData = buffer.data();
		const bool bReadFile = static_cast<bool>(ReadFile(pipe, bufferData, static_cast<DWORD>(buffer.size()), &count, &read));
		if (bReadFile)
		{
			return count;
		}

		DWORD error = GetLastError();
		const bool bPending = error == ERROR_IO_PENDING;
		if (bPending)
		{
			const std::stop_callback interrupt(stop, [&]() noexcept { CancelIoEx(pipe, &read); });
			const bool bGetOverlappedResult = static_cast<bool>(GetOverlappedResult(pipe, &read, &count, TRUE));
			if (bGetOverlappedResult)
			{
				return count;
			}

			error = GetLastError();
		}

		const bool bReadInterrupted = error == ERROR_OPERATION_ABORTED && stop.stop_requested();
		const bool bReadFailed = error != ERROR_BROKEN_PIPE && !bReadInterrupted;
		if (bReadFailed)
		{
			Windows::ThrowError("Failed to read child output", error);
		}

		return {};
	}

	static void DrainChildOutput(const ChildProcessRequest& request, HANDLE pipe, const WindowsOwnedProcess& child, ChildProcessResult& result)
	{
		std::stop_token stop = request.Cancellation;
		std::array<char, 4096> buffer{};
		for (;;)
		{
			const bool bStopRequested = stop.stop_requested();
			if (bStopRequested)
			{
				result.bCancelled = true;
				stop = {};
				const bool bTerminateProcessTreeDiffers = TerminateProcessTree(child) != ERROR_SUCCESS;
				if (bTerminateProcessTreeDiffers)
				{
					return;
				}
			}

			const std::optional<DWORD> count = ReadChildPipe(pipe, stop, buffer);
			const bool bHasCount = static_cast<bool>(count);
			if (!bHasCount)
			{
				const bool bIsStopRequested = stop.stop_requested();
				if (bIsStopRequested)
				{
					continue;
				}

				return;
			}

			const std::string_view output(buffer.data(), *count);
			result.CapturedOutput.append(output);
		}
	}

	void RunWindowsChildProcessToExit(const ChildProcessRequest& request, HANDLE cancel, WindowsOwnedProcess& child, ChildProcessResult& result)
	{
		Windows::Handle reader;
		Windows::Handle writer;
		CreateChildOutputPipe(reader, writer);

		const auto writerHandle = writer.get();
		LaunchOwnedWindowsProcess(request, request.Environment, writerHandle, child, result);
		writer.reset();

		const auto readerHandle = reader.get();
		DrainChildOutput(request, readerHandle, child, result);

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
