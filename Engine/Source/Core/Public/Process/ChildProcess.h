// Runs another program as a supervised child process: the request and its outcome.

#pragma once

#include "Core/Public/CoreAPI.h"

#include <cstdint>
#include <filesystem>
#include <functional>
#include <optional>
#include <stop_token>
#include <string>
#include <string_view>
#include <vector>

namespace Process
{
	struct EnvironmentOverride final
	{
		std::string Name;
		std::string Value;
	};

	using ChildProcessOutputCallback = std::function<void(std::string_view)>;

	struct ChildProcessRequest final
	{
		std::filesystem::path ExecutablePath;
		std::vector<std::string> Arguments;
		std::filesystem::path WorkingDirectory;
		std::vector<EnvironmentOverride> Environment;
		// Output capture applies to processes supervised through exit, not to a readiness launch.
		std::filesystem::path LogPath;
		ChildProcessOutputCallback OutputCallback;
		std::stop_token Cancellation;
		std::optional<std::string> ReadinessValue;
	};

	struct ChildProcessResult final
	{
		std::uint32_t ProcessId = 0;
		bool bReady = false;
		bool bCancelled = false;
		bool bExecutableNotFound = false;
		// Scratch storage is safe to remove when no launched child still owns it.
		bool bTreeSettled = true;
		int ExitCode = -1;
		std::string CapturedOutput;
		std::string FailureReason;

		SPARKLE_CORE_API bool Succeeded() const noexcept;
	};

	SPARKLE_CORE_API ChildProcessResult RunChildProcess(const ChildProcessRequest& request);
}
