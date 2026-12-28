// One piece of work handed to a worker lane, which its owner can poll and wait for without owning the lane's threads.

#include "Platform/Public/Threading/LaneTask.h"

#include "Core/Public/Diagnostics/Logger.h"
#include "Core/Public/Diagnostics/Verify.h"

#include <utility>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_laneTaskLogger, "Platform.LaneTask");

LaneTask::LaneTask(enki::TaskScheduler* lane, std::function<void()> work) :
	m_lane(lane),
	m_work(std::move(work))
{
}

LaneTask::~LaneTask() noexcept
{
	Wait();
}

void LaneTask::Start(std::uint32_t workerIndex)
{
	const bool bHasLane = static_cast<bool>(m_lane);
	if (!bHasLane)
	{
		m_work.Execute();
		return;
	}

	// Thread numbers begin with the lane's creator and its external slots; its own workers follow.
	const enki::TaskSchedulerConfig config = m_lane->GetConfig();
	m_work.threadNum = config.numExternalTaskThreads + 1 + workerIndex % config.numTaskThreadsToCreate;
	m_lane->AddPinnedTask(&m_work);
}

void LaneTask::Wait() noexcept
{
	const bool bIsComplete = IsComplete();
	if (bIsComplete)
	{
		return;
	}

	// enkiTS keeps one registration per thread for all schedulers, so a thread registered on another lane cannot wait here.
	const std::uint32_t thread = m_lane->GetThreadNum();
	const bool bGuest = thread == enki::NO_THREAD_NUM;
	const bool bCanWait = bGuest ? m_lane->RegisterExternalTaskThread() : thread == 0;
	if (!bCanWait)
	{
		Diagnostics::Fatal(g_laneTaskLogger, __FILE__, __LINE__, "Waiting for lane work requires the lanes' creator or a thread that can take the lane's external slot.");
	}

	m_lane->WaitforTask(&m_work);
	if (bGuest)
	{
		m_lane->DeRegisterExternalTaskThread();
	}
}
