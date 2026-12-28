// The engine's worker threads, divided into lanes so frame-critical, background and blocking I/O work cannot starve one another.

#pragma once

#include "Platform/Public/PlatformAPI.h"

#include <TaskScheduler.h>
#include <memory>

class SPARKLE_PLATFORM_API TaskLanes final
{
public:
	TaskLanes();
	~TaskLanes();

	TaskLanes(const TaskLanes&) = delete;
	TaskLanes& operator=(const TaskLanes&) = delete;

	// A null lane selects the caller's serial path: r.Tasks.SerialExecution, or zero workers on every lane.
	enki::TaskScheduler* GetFrameCritical() const noexcept
	{
		auto frameCritical = m_frameCritical.get();
		return frameCritical;
	}

	enki::TaskScheduler* GetBackground() const noexcept
	{
		auto background = m_background.get();
		return background;
	}

	enki::TaskScheduler* GetBlockingIo() const noexcept
	{
		auto blockingIo = m_blockingIo.get();
		return blockingIo;
	}

private:
	std::unique_ptr<enki::TaskScheduler> m_frameCritical;
	std::unique_ptr<enki::TaskScheduler> m_background;
	std::unique_ptr<enki::TaskScheduler> m_blockingIo;
};

// Holds a lane's external slot for the thread that constructs it, which may then wait on that lane's tasks.
class SPARKLE_PLATFORM_API ExternalLaneThread final
{
public:
	// A null lane is the serial path and has no slot. Throws when another thread already holds the slot.
	explicit ExternalLaneThread(enki::TaskScheduler* lane);
	~ExternalLaneThread() noexcept;

	ExternalLaneThread(const ExternalLaneThread&) = delete;
	ExternalLaneThread& operator=(const ExternalLaneThread&) = delete;

private:
	enki::TaskScheduler* m_lane;
};
