#pragma once

#include "Core/Public/CoreAPI.h"

#include <chrono>
#include <cstdint>

using Clock = std::chrono::steady_clock;
using TimePoint = Clock::time_point;
using Duration = std::chrono::duration<double>;

enum class TimeUnit : uint8_t
{
	Seconds,
	Milliseconds,
	Microseconds,
	Nanoseconds
};

enum class TimeDomain : uint8_t
{
	Unscaled,
	Scaled
};

struct TimeInfo
{
	uint64_t frameIndex = 0;
	Duration unscaledTime = Duration::zero();
	Duration scaledTime = Duration::zero();
	Duration unscaledDelta = Duration::zero();
	Duration scaledDelta = Duration::zero();
};

class SPARKLE_CORE_API Timer final
{
public:
	Timer() noexcept;
	~Timer() = default;

	Timer(const Timer&) = delete;
	Timer& operator=(const Timer&) = delete;
	Timer(Timer&&) = delete;
	Timer& operator=(Timer&&) = delete;

	void Tick() noexcept;

	TimeInfo GetTimeInfo() const noexcept { return m_timeInfo; }

	uint64_t GetFrameCount() const noexcept { return m_timeInfo.frameIndex; }

	double GetDelta(TimeDomain domain, TimeUnit unit = TimeUnit::Milliseconds) const noexcept;

private:
	static double ToUnit(Duration d, TimeUnit u) noexcept;

	TimePoint m_last{};
	TimeInfo m_timeInfo{};
};
