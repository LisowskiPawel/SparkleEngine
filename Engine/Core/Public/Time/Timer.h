#pragma once

#include "Core/Public/CoreAPI.h"

#include <chrono>
#include <cstdint>

class SPARKLE_CORE_API Timer final
{
public:
	Timer() noexcept;
	Timer(const Timer&) = delete;
	Timer& operator=(const Timer&) = delete;

	void Tick() noexcept;

	std::chrono::duration<double> GetDelta() const noexcept { return m_delta; }

	std::uint64_t GetFrameCount() const noexcept { return m_frameCount; }

private:
	std::chrono::steady_clock::time_point m_last;
	std::chrono::duration<double> m_delta{};
	std::uint64_t m_frameCount = 0;
};
