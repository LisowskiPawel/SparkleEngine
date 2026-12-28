// One piece of work handed to a worker lane, which its owner can poll and wait for without owning the lane's threads.

#pragma once

#include "Platform/Public/PlatformAPI.h"

#include <TaskScheduler.h>
#include <cstdint>
#include <functional>

class SPARKLE_PLATFORM_API LaneTask final
{
public:
	// A null lane is the serial path: Start runs the work on the caller.
	LaneTask(enki::TaskScheduler* lane, std::function<void()> work);

	// Waits for started work, because the work refers to state its owner is about to destroy.
	~LaneTask() noexcept;

	LaneTask(const LaneTask&) = delete;
	LaneTask& operator=(const LaneTask&) = delete;

	// Runs on one of the lane's own workers, chosen by the index, and never on a thread that waits on the lane.
	void Start(std::uint32_t workerIndex);

	// True before Start and once the work has run.
	bool IsComplete() const noexcept
	{
		const bool bComplete = m_work.GetIsComplete();
		return bComplete;
	}

	// The caller must be the lanes' creator or a thread that is registered on no lane.
	void Wait() noexcept;

private:
	enki::TaskScheduler* m_lane;
	enki::LambdaPinnedTask m_work;
};
