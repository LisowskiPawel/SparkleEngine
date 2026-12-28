// The ordered hand-off channel from the game thread to the render thread, with back-pressure and a clean shutdown.

#pragma once

#include "Concurrency/RenderThreadCommand.h"

#include <condition_variable>
#include <deque>
#include <mutex>
#include <optional>

enum class RenderThreadCommandAdmission : std::uint8_t
{
	Accepted,
	Full,
	Closed,
};

class RenderThreadCommandQueue final
{
public:
	bool WaitPush(RenderThreadCommand command);
	RenderThreadCommandAdmission TryPush(RenderThreadCommand command);
	std::optional<RenderThreadCommand> WaitPop();
	std::deque<RenderThreadCommand> Drain();
	void Close() noexcept;

private:
	static constexpr std::size_t Capacity = 64;

	std::mutex m_mutex;
	std::condition_variable m_notEmpty;
	std::condition_variable m_notFull;
	std::deque<RenderThreadCommand> m_commands;
	bool m_bClosed = false;
};
