#include "Process/Windows/ChildProcessWindows.h"
#include "Process/ProcessReadinessEnvironment.h"
#include "Strings/StringUtils.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <fstream>
#include <stop_token>
#include <string>
#include <vector>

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

	static bool CreateChildReadinessEvent(Windows::Handle& readinessEvent, std::wstring& eventName, ChildProcessResult& result)
	{
		static std::atomic_uint64_t nextReadinessIdentity{1};
		const DWORD processId = GetCurrentProcessId();
		const auto readinessIdentity = nextReadinessIdentity.fetch_add(1, std::memory_order_relaxed);
		eventName = L"Local\\Sparkle.ProcessReadiness." + std::to_wstring(processId) + L"." + std::to_wstring(readinessIdentity);
		const HANDLE eventHandle = CreateEventW(nullptr, TRUE, FALSE, eventName.c_str());
		readinessEvent.reset(eventHandle);
		if (!readinessEvent)
		{
			result.FailureReason = "Failed to create the child readiness event: " + FormatWindowsProcessError(GetLastError());
			return false;
		}
		return true;
	}

	static bool OpenChildReadinessOutput(const std::filesystem::path& logPath, Windows::Handle& outputFile, ChildProcessResult& result)
	{
		SECURITY_ATTRIBUTES security{sizeof(SECURITY_ATTRIBUTES), nullptr, TRUE};
		const bool bLogOutput = !logPath.empty();
		const HANDLE output = CreateFileW(
		    bLogOutput ? logPath.c_str() : L"NUL",
		    GENERIC_WRITE,
		    FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
		    &security,
		    bLogOutput ? CREATE_ALWAYS : OPEN_EXISTING,
		    FILE_ATTRIBUTE_NORMAL,
		    nullptr);
		outputFile.reset(output);
		if (!outputFile)
		{
			result.FailureReason = "Failed to redirect child process output: " + FormatWindowsProcessError(GetLastError());
			return false;
		}
		return true;
	}

	static std::vector<EnvironmentOverride> BuildReadinessEnvironment(const ChildProcessRequest& request, std::wstring_view eventName)
	{
		std::vector<Process::EnvironmentOverride> environmentOverrides = request.Environment;
		environmentOverrides.push_back({ReadinessEventEnvironmentVariable, Strings::ToNarrow(eventName)});
		environmentOverrides.push_back({ReadinessValueEnvironmentVariable, *request.ReadinessValue});
		return environmentOverrides;
	}

	static bool VerifyChildAfterReadiness(WindowsOwnedProcess& child, ChildProcessResult& result)
	{
		boost::system::error_code error;
		const bool bRunning = child.Process.running(error);
		if (error)
		{
			result.FailureReason = "Child process observation failed during readiness verification: " + error.message();
			return false;
		}
		if (!bRunning)
		{
			result.ExitCode = child.Process.exit_code();
			result.FailureReason = "Child exited during readiness verification.";
			return false;
		}
		return true;
	}

	static void ReleaseReadyChildProcess(WindowsOwnedProcess& child, ChildProcessResult& result)
	{
		if (!VerifyChildAfterReadiness(child, result))
		{
			return;
		}
		JOBOBJECT_EXTENDED_LIMIT_INFORMATION releasedLimits{};
		if (!SetInformationJobObject(child.Job.get(), JobObjectExtendedLimitInformation, &releasedLimits, sizeof(releasedLimits)))
		{
			result.FailureReason = "Application became ready, but process ownership could not be transferred: " + FormatWindowsProcessError(GetLastError());
			return;
		}
		JOBOBJECT_ASSOCIATE_COMPLETION_PORT releasedCompletion{};
		if (!SetInformationJobObject(child.Job.get(), JobObjectAssociateCompletionPortInformation, &releasedCompletion, sizeof(releasedCompletion)))
		{
			result.FailureReason = "Application ownership transfer could not release completion observation: " + FormatWindowsProcessError(GetLastError());
			return;
		}
		child.Process.detach();
		child.Job.reset();
		child.JobCompletion.reset();
		result.bReady = true;
		result.ExitCode = 0;
	}

	static void WaitForChildReadiness(const ChildProcessRequest& request, WindowsOwnedProcess& child, const Windows::Handle& readinessEvent, ChildProcessResult& result)
	{
		const auto cancelEvent = CreateChildCancellationEvent(result);
		if (!cancelEvent)
		{
			return;
		}

		std::stop_callback cancellationWake(request.Cancellation, [event = cancelEvent.get()] { SetEvent(event); });

		std::streamoff consumedLogBytes = 0;
		const std::array<HANDLE, 3> waits = {child.Process.native_handle(), readinessEvent.get(), cancelEvent.get()};
		while (true)
		{
			const DWORD waitResult = WaitForMultipleObjects(static_cast<DWORD>(waits.size()), waits.data(), FALSE, 50);
			const DWORD waitError = waitResult == WAIT_FAILED ? GetLastError() : ERROR_SUCCESS;
			if (!request.LogPath.empty())
			{
				ConsumeLogOutput(request, result, consumedLogBytes);
			}
			if (waitResult == WAIT_TIMEOUT)
			{
				continue;
			}
			if (waitResult == WAIT_OBJECT_0)
			{
				result.ExitCode = child.Process.wait();
				result.FailureReason = "Child process exited before reporting application readiness.";
				return;
			}
			if (waitResult == WAIT_OBJECT_0 + 1)
			{
				ReleaseReadyChildProcess(child, result);
				return;
			}
			if (waitResult == WAIT_OBJECT_0 + 2)
			{
				result.bCancelled = true;
				return;
			}

			result.FailureReason = "Failed while waiting for application readiness: " + FormatWindowsProcessError(waitError);
			return;
		}
	}

	void RunWindowsChildProcessUntilReady(const ChildProcessRequest& request, WindowsOwnedProcess& child, ChildProcessResult& result)
	{
		Windows::Handle readinessEvent;
		std::wstring eventName;
		if (!CreateChildReadinessEvent(readinessEvent, eventName, result))
		{
			return;
		}
		Windows::Handle outputFile;
		if (!OpenChildReadinessOutput(request.LogPath, outputFile, result))
		{
			return;
		}

		const auto environmentOverrides = BuildReadinessEnvironment(request, eventName);
		if (!LaunchOwnedWindowsProcess(request, environmentOverrides, outputFile.get(), result, child))
		{
			return;
		}
		outputFile.reset();
		WaitForChildReadiness(request, child, readinessEvent, result);
	}
}
