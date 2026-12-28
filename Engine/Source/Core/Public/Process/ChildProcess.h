// Runs another program as a supervised child process: the request and its outcome.

#pragma once

#include "Core/Public/CoreAPI.h"

#include <cstdint>
#include <filesystem>
#include <optional>
#include <stop_token>
#include <string>
#include <vector>

namespace Process
{
	struct EnvironmentOverride final
	{
		std::string Name;
		std::string Value;
	};

	struct ChildProcessRequest final
	{
		std::filesystem::path ExecutablePath;
		std::vector<std::string> Arguments;
		std::filesystem::path WorkingDirectory;
		std::vector<EnvironmentOverride> Environment;
		std::stop_token Cancellation;
		std::optional<std::string> ReadinessValue;
	};

	struct ChildProcessResult final
	{
		std::uint32_t ProcessId = 0;
		bool bReady = false;
		bool bCancelled = false;
		bool bExecutableNotFound = false;
		int ExitCode = -1;

		// Empty for a readiness launch.
		std::string CapturedOutput;
		std::string FailureReason;

		SPARKLE_CORE_API bool Succeeded() const noexcept;
	};

	SPARKLE_CORE_API ChildProcessResult RunChildProcess(const ChildProcessRequest& request);
}
