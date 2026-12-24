#include "CookTaskRange/Public/CookTaskRange.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Strings/StringUtils.h"
#include "ToolSupport/Public/ToolConsole.h"

#include <TaskScheduler.h>
#include <algorithm>
#include <exception>
#include <format>
#include <limits>
#include <mutex>
#include <string>
#include <thread>

namespace Cooking
{
	class CookProgress final
	{
	public:
		CookProgress(std::string_view label, std::size_t total) :
			m_label(label),
			m_total(total)
		{
		}

		void Complete(const std::filesystem::path& source)
		{
			const std::scoped_lock lock(m_mutex);
			++m_completed;
			const double percent = 100.0 * static_cast<double>(m_completed) / static_cast<double>(m_total);
			ToolConsole::Progress(std::format("({:5.1f}%) {}: {}", percent, m_label, Strings::ToNarrow(source.filename().native())));
		}

		void Fail(std::size_t index, const std::filesystem::path& source, std::string_view error)
		{
			const std::scoped_lock lock(m_mutex);
			if (index < m_firstFailedItem)
			{
				m_firstFailedItem = index;
				m_failure = std::format("{}: {}", Strings::ToNarrow(source.native()), error);
			}
		}

		void ThrowFirstFailure() const
		{
			if (!m_failure.empty())
			{
				throw Diagnostics::Error(m_failure);
			}
		}

	private:
		std::string_view m_label;
		std::size_t m_total;
		std::size_t m_completed = 0;
		std::size_t m_firstFailedItem = m_total;
		std::string m_failure;
		std::mutex m_mutex;
	};

	// enkiTS cannot unwind a partial start while its launched workers still use the scheduler.
	static void StartCookWorkers(enki::TaskScheduler& scheduler, std::uint32_t workers) noexcept
	{
		auto config = scheduler.GetConfig();
		config.numTaskThreadsToCreate = workers;
		scheduler.Initialize(config);
	}

	void RunCookRange(
		std::string_view label,
		std::size_t count,
		const std::function<void(std::size_t)>& prepare,
		const std::function<std::filesystem::path(std::size_t)>& source,
		std::optional<std::uint32_t> maximumWorkers)
	{
		if (count > (std::numeric_limits<std::uint32_t>::max)())
		{
			throw Diagnostics::Error("Cook item count exceeds task capacity.");
		}
		if (count == 0)
		{
			return;
		}

		const auto hardwareThreads = std::max(1u, std::thread::hardware_concurrency());
		const auto assetWorkerLimit = std::clamp(hardwareThreads - 1, 1u, 4u);
		const auto workerLimit = std::clamp(maximumWorkers.value_or(assetWorkerLimit), 1u, hardwareThreads);
		const auto taskCount = static_cast<std::uint32_t>(count);
		CookProgress progress(label, count);
		enki::TaskSet range(
			taskCount,
			[&](enki::TaskSetPartition partition, std::uint32_t) noexcept
			{
				for (auto index = partition.start; index < partition.end; ++index)
				{
					try
					{
						prepare(index);
						progress.Complete(source(index));
					}
					catch (const std::exception& error)
					{
						progress.Fail(index, source(index), error.what());
					}
				}
			});
		enki::TaskScheduler scheduler;
		StartCookWorkers(scheduler, std::min(workerLimit, taskCount) - 1);
		scheduler.AddTaskSetToPipe(&range);
		scheduler.WaitforTask(&range);
		progress.ThrowFirstFailure();
	}
}
