// The ordered hand-off channel from the game thread to the render thread, with back-pressure and a clean shutdown.

#include "Concurrency/RenderThreadCommandQueue.h"

#include <utility>

bool RenderThreadCommandQueue::WaitPush(RenderThreadCommand command)
{
	{
		std::unique_lock lock(m_mutex);
		m_notFull.wait(
			lock,
			[this]
			{
				const bool bMatches = m_bClosed || m_commands.size() < Capacity;
				return bMatches;
			});
		if (m_bClosed)
		{
			return false;
		}

		m_commands.push_back(std::move(command));
	}

	m_notEmpty.notify_one();
	return true;
}

RenderThreadCommandAdmission RenderThreadCommandQueue::TryPush(RenderThreadCommand command)
{
	{
		std::lock_guard lock(m_mutex);
		if (m_bClosed)
		{
			return RenderThreadCommandAdmission::Closed;
		}

		const bool bCommandsSizeMatches = m_commands.size() == Capacity;
		if (bCommandsSizeMatches)
		{
			return RenderThreadCommandAdmission::Full;
		}

		m_commands.push_back(std::move(command));
	}

	m_notEmpty.notify_one();
	return RenderThreadCommandAdmission::Accepted;
}

std::optional<RenderThreadCommand> RenderThreadCommandQueue::WaitPop()
{
	std::unique_lock lock(m_mutex);
	m_notEmpty.wait(
		lock,
		[this]
		{
			const bool bMatches = m_bClosed || !m_commands.empty();
			return bMatches;
		});

	const bool bNoCommand = m_bClosed || m_commands.empty();
	if (bNoCommand)
	{
		return std::nullopt;
	}

	RenderThreadCommand command = std::move(m_commands.front());
	m_commands.pop_front();
	lock.unlock();
	m_notFull.notify_one();
	return command;
}

std::deque<RenderThreadCommand> RenderThreadCommandQueue::Drain()
{
	std::deque<RenderThreadCommand> commands;
	{
		std::lock_guard lock(m_mutex);
		commands.swap(m_commands);
	}

	m_notFull.notify_all();
	return commands;
}

void RenderThreadCommandQueue::Close() noexcept
{
	{
		std::lock_guard lock(m_mutex);
		m_bClosed = true;
	}

	m_notEmpty.notify_all();
	m_notFull.notify_all();
}
