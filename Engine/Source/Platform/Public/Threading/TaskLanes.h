// Owns the engine's worker threads as three task schedulers: frame-critical, background and blocking I/O.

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

	// A null lane selects the caller's serial path: task.SerialExecution, or zero workers on every lane.
	enki::TaskScheduler* GetFrameCritical() const noexcept { return m_frameCritical.get(); }

	enki::TaskScheduler* GetBackground() const noexcept { return m_background.get(); }

	enki::TaskScheduler* GetBlockingIo() const noexcept { return m_blockingIo.get(); }

private:
	std::unique_ptr<enki::TaskScheduler> m_frameCritical;
	std::unique_ptr<enki::TaskScheduler> m_background;
	std::unique_ptr<enki::TaskScheduler> m_blockingIo;
};
