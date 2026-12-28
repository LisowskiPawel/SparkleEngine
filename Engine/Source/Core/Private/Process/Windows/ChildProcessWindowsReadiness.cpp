// Supervises a child process until it reports readiness, then lets it outlive the parent.

#include "Process/Windows/ChildProcessWindows.h"
#include "Process/ProcessReadinessEnvironment.h"

#include <atomic>
#include <format>

namespace Process
{
	static void ReleaseReadyChild(WindowsOwnedProcess& child, ChildProcessResult& result)
	{
		JOBOBJECT_EXTENDED_LIMIT_INFORMATION limits{};
		const auto jobHandle = child.Job.get();
		const bool bJobReleased = SetInformationJobObject(jobHandle, JobObjectExtendedLimitInformation, &limits, sizeof(limits)) != FALSE;
		Windows::Require(bJobReleased, "Failed to transfer ready child ownership");

		child.Job.reset();
		result.bReady = true;
		result.ExitCode = 0;
	}

	void RunWindowsChildProcessUntilReady(const ChildProcessRequest& request, HANDLE cancel, WindowsOwnedProcess& child, ChildProcessResult& result)
	{
		static std::atomic_uint64_t nextReadinessIdentity{1};
		const std::uint64_t identity = nextReadinessIdentity.fetch_add(1, std::memory_order_relaxed);
		const auto currentProcessId = GetCurrentProcessId();
		const std::string name = std::format("Local\\Sparkle.ProcessReadiness.{}.{}", currentProcessId, identity);
		auto* const nameText = name.c_str();
		const Windows::Handle ready(CreateEventA(nullptr, TRUE, FALSE, nameText));
		Windows::Require(ready != nullptr, "Failed to create the child readiness event");

		std::vector<EnvironmentOverride> environment = request.Environment;
		environment.push_back({ReadinessEventEnvironmentVariable, name});
		environment.push_back({ReadinessValueEnvironmentVariable, *request.ReadinessValue});

		const Windows::Handle output = OpenInheritableNullDevice(GENERIC_WRITE);
		const auto outputHandle = output.get();
		LaunchOwnedWindowsProcess(request, environment, outputHandle, child, result);

		// The lowest signaled index wins, so an exited child is never reported as ready.
		const HANDLE waits[]{child.Process.get(), cancel, ready.get()};
		const DWORD state = WaitForMultipleObjects(3, waits, FALSE, INFINITE);
		Windows::Require(state != WAIT_FAILED, "Failed while waiting for child readiness");

		result.bCancelled = request.Cancellation.stop_requested();
		if (result.bCancelled)
		{
			return;
		}

		const bool bSignaled = state == WAIT_OBJECT_0;
		if (bSignaled)
		{
			result.ExitCode = ReadChildExitCode(child);
			result.FailureReason = "Child process exited before reporting application readiness.";
			return;
		}

		ReleaseReadyChild(child, result);
	}
}
