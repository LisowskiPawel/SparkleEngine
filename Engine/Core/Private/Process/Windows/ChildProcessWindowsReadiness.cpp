#include "Process/Windows/ChildProcessWindows.h"
#include "Process/ProcessReadinessEnvironment.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <fstream>

namespace Process
{
	static void ConsumeLogOutput(const ChildProcessRequest& request, ChildProcessResult& result, std::streamoff& consumedBytes)
	{
		std::ifstream input(request.LogPath, std::ios::binary | std::ios::ate);
		const std::streamoff observedEnd = input.tellg();
		input.seekg(consumedBytes);
		std::array<char, 4096> buffer{};
		// A growing writer must not keep this poll from reaching readiness or cancellation.
		while (input && consumedBytes < observedEnd)
		{
			const auto pendingBytes = observedEnd - consumedBytes;
			const auto readSize = std::min(static_cast<std::streamoff>(buffer.size()), pendingBytes);
			input.read(buffer.data(), readSize);
			const std::streamsize bytesRead = input.gcount();
			if (bytesRead <= 0)
			{
				break;
			}
			CaptureChildOutput(request, result, std::string_view(buffer.data(), static_cast<std::size_t>(bytesRead)));
			consumedBytes += bytesRead;
		}
	}

	static Windows::Handle OpenChildLog(const std::filesystem::path& path)
	{
		SECURITY_ATTRIBUTES inheritable{sizeof(SECURITY_ATTRIBUTES), nullptr, TRUE};
		const bool bHasLog = !path.empty();
		auto file = Windows::OwnHandle(CreateFileW(
			bHasLog ? path.c_str() : L"NUL",
			GENERIC_WRITE,
			FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
			&inheritable,
			bHasLog ? CREATE_ALWAYS : OPEN_EXISTING,
			FILE_ATTRIBUTE_NORMAL,
			nullptr));

		RequireWindowsProcessOperation(static_cast<bool>(file), "Failed to redirect child process output");
		return file;
	}

	static void ReleaseReadyChild(WindowsOwnedProcess& child, ChildProcessResult& result)
	{
		const DWORD state = WaitForSingleObject(child.Process.get(), 0);
		if (state == WAIT_OBJECT_0)
		{
			result.ExitCode = ReadChildExitCode(child.Process.get());
			result.FailureReason = "Child exited during readiness verification.";
			return;
		}
		if (state != WAIT_TIMEOUT)
		{
			ThrowWindowsProcessError("Failed to verify child readiness");
		}
		JOBOBJECT_EXTENDED_LIMIT_INFORMATION limits{};
		JOBOBJECT_ASSOCIATE_COMPLETION_PORT port{};
		const bool bReleasedJob = SetInformationJobObject(child.Job.get(), JobObjectExtendedLimitInformation, &limits, sizeof(limits)) != FALSE;
		const bool bReleasedPort = bReleasedJob && SetInformationJobObject(child.Job.get(), JobObjectAssociateCompletionPortInformation, &port, sizeof(port)) != FALSE;
		RequireWindowsProcessOperation(bReleasedPort, "Failed to transfer ready child ownership");
		child.Job.reset();
		result.bReady = true;
		result.bTreeSettled = false;
		result.ExitCode = 0;
	}

	static void WaitForChildReadiness(const ChildProcessRequest& request, HANDLE ready, HANDLE cancel, WindowsOwnedProcess& child, ChildProcessResult& result)
	{
		const HANDLE waits[]{cancel, child.Process.get(), ready};
		std::streamoff consumedBytes = 0;
		const DWORD interval = request.LogPath.empty() ? INFINITE : 50;
		DWORD state;
		do
		{
			state = WaitForMultipleObjects(3, waits, FALSE, interval);
			if (state == WAIT_FAILED)
			{
				ThrowWindowsProcessError("Failed while waiting for child readiness");
			}
			if (!request.LogPath.empty())
			{
				ConsumeLogOutput(request, result, consumedBytes);
			}
		} while (state == WAIT_TIMEOUT);

		const bool bCancelled = state == WAIT_OBJECT_0 || request.Cancellation.stop_requested();
		if (bCancelled)
		{
			result.bCancelled = true;
		}
		else if (state == WAIT_OBJECT_0 + 1)
		{
			result.ExitCode = ReadChildExitCode(child.Process.get());
			result.FailureReason = "Child process exited before reporting application readiness.";
		}
		else
		{
			ReleaseReadyChild(child, result);
		}
	}

	void RunWindowsChildProcessUntilReady(const ChildProcessRequest& request, HANDLE cancel, WindowsOwnedProcess& child, ChildProcessResult& result)
	{
		static std::atomic_uint64_t nextReadinessIdentity{1};
		const auto identity = nextReadinessIdentity.fetch_add(1, std::memory_order_relaxed);
		const std::string name = "Local\\Sparkle.ProcessReadiness." + std::to_string(GetCurrentProcessId()) + "." + std::to_string(identity);
		const Windows::Handle ready(CreateEventA(nullptr, TRUE, FALSE, name.c_str()));
		RequireWindowsProcessOperation(static_cast<bool>(ready), "Failed to create the child readiness event");

		auto environment = request.Environment;
		environment.push_back({ReadinessEventEnvironmentVariable, name});
		environment.push_back({ReadinessValueEnvironmentVariable, *request.ReadinessValue});
		auto output = OpenChildLog(request.LogPath);
		LaunchOwnedWindowsProcess(request, environment, output.get(), child, result);
		output.reset();
		WaitForChildReadiness(request, ready.get(), cancel, child, result);
	}
}
