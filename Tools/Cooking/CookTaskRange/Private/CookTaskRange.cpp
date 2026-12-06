#include "CookTaskRange.h"

#include "Core/Public/Diagnostics/Error.h"

#include <TaskScheduler_c.h>
#include <algorithm>
#include <limits>
#include <memory>
#include <new>
#include <thread>

namespace Cooking
{
	std::uint32_t CookWorkerCount() noexcept
	{
		const auto hardwareThreads = std::max(1u, std::thread::hardware_concurrency());
		return std::clamp(hardwareThreads - 1, 1u, 4u);
	}

	void RunCookRange(std::size_t count, std::uint32_t workers, CookRange run, void* context)
	{
		if (count > (std::numeric_limits<std::uint32_t>::max)())
		{
			throw Diagnostics::Error("Cook item count exceeds task capacity.");
		}
		if (count == 0)
		{
			return;
		}

		const auto taskCount = static_cast<std::uint32_t>(count);
		if (workers == 1 || taskCount == 1)
		{
			run(0, taskCount, 0, context);
			return;
		}

		auto scheduler = std::unique_ptr<enkiTaskScheduler, decltype(&enkiDeleteTaskScheduler)>(enkiNewTaskScheduler(), enkiDeleteTaskScheduler);
		if (!scheduler)
		{
			throw std::bad_alloc();
		}
		auto config = enkiGetTaskSchedulerConfig(scheduler.get());
		config.numTaskThreadsToCreate = std::min(workers, taskCount) - 1;
		config.numExternalTaskThreads = 0;
		char error[256]{};
		if (!enkiTryInitTaskSchedulerWithConfig(scheduler.get(), config, error, sizeof(error)))
		{
			throw Diagnostics::Error(error);
		}

		const auto deleteRange = [&scheduler](enkiTaskSet* task)
		{
			enkiDeleteTaskSet(scheduler.get(), task);
		};
		std::unique_ptr<enkiTaskSet, decltype(deleteRange)> range(enkiCreateTaskSet(scheduler.get(), run), deleteRange);
		if (!range)
		{
			throw std::bad_alloc();
		}
		enkiSetParamsTaskSet(range.get(), {context, taskCount, 1, 0});
		enkiAddTaskSet(scheduler.get(), range.get());
		enkiWaitForTaskSet(scheduler.get(), range.get());
	}
}
