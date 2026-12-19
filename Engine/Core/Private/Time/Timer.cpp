#include "Time/Timer.h"

Timer::Timer() noexcept :
    m_last(std::chrono::steady_clock::now())
{
}

void Timer::Tick() noexcept
{
	const auto now = std::chrono::steady_clock::now();
	m_delta = now - m_last;
	m_last = now;
	++m_frameCount;
}
