#include "Process/Windows/ChildProcessWindows.h"
#include "Process/ProcessReadinessEnvironment.h"

#include <atomic>
#include <format>

namespace Process
{
	void RunWindowsChildProcessUntilReady(const ChildProcessRequest& request, HANDLE cancel, WindowsOwnedProcess& child, ChildProcessResult& result)
	{
		static std::atomic_uint64_t nextReadinessIdentity{1};
		const auto identity = nextReadinessIdentity.fetch_add(1, std::memory_order_relaxed);
		const auto name = std::format("Local\\Sparkle.ProcessReadiness.{}.{}", GetCurrentProcessId(), identity);
		const Windows::Handle ready(CreateEventA(nullptr, TRUE, FALSE, name.c_str()));
		RequireWindowsProcessOperation(static_cast<bool>(ready), "Failed to create the child readiness event");

		auto environment = request.Environment;
		environment.push_back({ReadinessEventEnvironmentVariable, name});
		environment.push_back({ReadinessValueEnvironmentVariable, *request.ReadinessValue});
		SECURITY_ATTRIBUTES inheritable{sizeof(SECURITY_ATTRIBUTES), nullptr, TRUE};
		const auto output = Windows::OwnHandle(CreateFileW(L"NUL", GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, &inheritable, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr));
		RequireWindowsProcessOperation(static_cast<bool>(output), "Failed to redirect child process output");
		LaunchOwnedWindowsProcess(request, environment, output.get(), child, result);
		WaitForWindowsChild(request, cancel, ready.get(), child, result);
	}
}
