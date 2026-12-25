// Supervises a child process until it reports readiness, then releases it from the owning job.

#include "Process/Windows/ChildProcessWindows.h"
#include "Process/ProcessReadinessEnvironment.h"

#include <atomic>
#include <format>

namespace Process
{
	static void ReleaseReadyChild(WindowsOwnedProcess& child, ChildProcessResult& result)
	{
		JOBOBJECT_EXTENDED_LIMIT_INFORMATION limits{};
		JOBOBJECT_ASSOCIATE_COMPLETION_PORT port{};
		const bool bJobReleased = SetInformationJobObject(child.Job.get(), JobObjectExtendedLimitInformation, &limits, sizeof(limits)) != FALSE;
		const bool bPortReleased = bJobReleased && SetInformationJobObject(child.Job.get(), JobObjectAssociateCompletionPortInformation, &port, sizeof(port)) != FALSE;
		Windows::Require(bPortReleased, "Failed to transfer ready child ownership");

		child.Job.reset();
		result.bReady = true;
		result.bTreeSettled = false;
		result.ExitCode = 0;
	}

	void RunWindowsChildProcessUntilReady(const ChildProcessRequest& request, HANDLE cancel, WindowsOwnedProcess& child, ChildProcessResult& result)
	{
		static std::atomic_uint64_t nextReadinessIdentity{1};
		const std::uint64_t identity = nextReadinessIdentity.fetch_add(1, std::memory_order_relaxed);
		const std::string name = std::format("Local\\Sparkle.ProcessReadiness.{}.{}", GetCurrentProcessId(), identity);
		const Windows::Handle ready(CreateEventA(nullptr, TRUE, FALSE, name.c_str()));
		Windows::Require(ready != nullptr, "Failed to create the child readiness event");

		std::vector<EnvironmentOverride> environment = request.Environment;
		environment.push_back({ReadinessEventEnvironmentVariable, name});
		environment.push_back({ReadinessValueEnvironmentVariable, *request.ReadinessValue});
		const Windows::Handle output = OpenInheritableNullDevice(GENERIC_WRITE);
		LaunchOwnedWindowsProcess(request, environment, output.get(), child, result);

		// The lowest signaled index wins, so an exited child is never reported as ready.
		const HANDLE waits[]{child.Process.get(), cancel, ready.get()};
		const DWORD state = WaitForMultipleObjects(3, waits, FALSE, INFINITE);
		Windows::Require(state != WAIT_FAILED, "Failed while waiting for child readiness");
		result.bCancelled = request.Cancellation.stop_requested();
		if (result.bCancelled)
		{
			return;
		}
		if (state == WAIT_OBJECT_0)
		{
			result.ExitCode = ReadChildExitCode(child);
			result.FailureReason = "Child process exited before reporting application readiness.";
			return;
		}

		ReleaseReadyChild(child, result);
	}
}
