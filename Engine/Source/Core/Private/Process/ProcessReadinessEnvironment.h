// The contract by which a parent process hands a readiness request to the child it launches.

#pragma once

namespace Process
{
	inline constexpr char ReadinessEventEnvironmentVariable[] = "SPARKLE_PROCESS_READINESS_EVENT";
	inline constexpr char ReadinessValueEnvironmentVariable[] = "SPARKLE_PROCESS_READINESS_VALUE";
}
