#include "CookTaskRange.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Strings/StringUtils.h"
#include "ToolConsole.h"

#include <TaskScheduler.h>
#include <algorithm>
#include <chrono>
#include <condition_variable>
#include <exception>
#include <format>
#include <limits>
#include <mutex>
#include <optional>
#include <thread>
#include <vector>

namespace Cooking
{
	class CookProgress final
	{
	public:
		CookProgress(std::string_view label, std::uint32_t total, std::uint32_t workers, const std::function<std::filesystem::path(std::size_t)>& source) :
			m_label(label),
			m_total(total),
			m_reportEvery(1 + (total - 1) / 10),
			m_source(source)
		{
			m_active.reserve(workers);
		}

		void RethrowFailure() const
		{
			if (!m_failure)
			{
				return;
			}
			const auto path = Strings::ToNarrow(m_source(m_firstFailedItem).wstring());
			try
			{
				std::rethrow_exception(m_failure);
			}
			catch (const std::exception& error)
			{
				throw Diagnostics::Error(std::format("{}: {}", path, error.what()));
			}
			catch (...)
			{
				throw Diagnostics::Error(std::format("{}: Unknown cook failure.", path));
			}
		}

		void Start(std::size_t index)
		{
			const std::scoped_lock lock(m_mutex);
			const bool bWasIdle = m_active.empty();
			m_active.push_back({index, Clock::now()});
			const bool bFirstReport = m_lastReport == Clock::time_point{};
			const bool bLastItemStarted = m_settled == m_total - 1 && m_active.size() == 1;
			if (bFirstReport || bLastItemStarted)
			{
				Report();
			}
			if (bWasIdle)
			{
				m_wait.notify_one();
			}
		}

		void Finish(std::size_t index, const std::exception_ptr& failure)
		{
			const std::scoped_lock lock(m_mutex);
			std::erase_if(m_active, [index](const ActiveItem& item) { return item.index == index; });
			if (failure && index < m_firstFailedItem)
			{
				m_firstFailedItem = index;
				m_failure = failure;
			}
			++m_settled;
			const bool bSucceeded = !failure;
			m_completed += bSucceeded;
			if (m_completed - m_lastReportedCount >= m_reportEvery || m_settled >= m_total - 1)
			{
				const bool bLastItemPending = m_settled == m_total - 1;
				Report(bSucceeded && !bLastItemPending ? std::optional{index} : std::nullopt);
			}
		}

		void Watch(std::stop_token stop)
		{
			constexpr auto interval = std::chrono::seconds(15);
			std::unique_lock lock(m_mutex);
			while (!stop.stop_requested())
			{
				if (m_active.empty())
				{
					m_wait.wait(lock, stop, [this] { return !m_active.empty(); });
					continue;
				}
				m_wait.wait_until(lock, stop, m_lastReport + interval, [] { return false; });
				const bool bStillCooking = !stop.stop_requested() && !m_active.empty();
				const bool bReportDue = bStillCooking && Clock::now() - m_lastReport >= interval;
				if (bReportDue)
				{
					Report(std::nullopt, true);
				}
			}
		}

	private:
		using Clock = std::chrono::steady_clock;

		struct ActiveItem final
		{
			std::size_t index;
			Clock::time_point started;
		};

		void Report(std::optional<std::size_t> finished = std::nullopt, bool bHeartbeat = false) noexcept
		{
			m_lastReport = Clock::now();
			m_lastReportedCount = m_completed;
			try
			{
				auto line = std::format("{} {}/{}", m_label, m_completed, m_total);
				if (finished)
				{
					const auto name = Strings::ToNarrow(m_source(*finished).filename().wstring());
					line += " | finished " + name;
				}
				else if (!m_active.empty())
				{
					const auto& oldest = m_active.front();
					const auto name = Strings::ToNarrow(m_source(oldest.index).filename().wstring());
					line += " | active " + name;
					if (bHeartbeat)
					{
						const auto elapsed = std::chrono::duration_cast<std::chrono::seconds>(m_lastReport - oldest.started);
						line += std::format(" ({}s active)", elapsed.count());
					}
					if (m_active.size() > 1)
					{
						line += std::format(" (+{} active)", m_active.size() - 1);
					}
				}
				ToolConsole::Progress(line);
			}
			catch (...)
			{
				// Console output must not interrupt cooking or its failure reporting.
			}
		}

		std::string_view m_label;
		std::uint32_t m_total;
		std::size_t m_reportEvery;
		const std::function<std::filesystem::path(std::size_t)>& m_source;
		std::vector<ActiveItem> m_active;
		std::size_t m_firstFailedItem = m_total;
		std::exception_ptr m_failure;
		std::size_t m_completed = 0;
		std::size_t m_settled = 0;
		std::size_t m_lastReportedCount = 0;
		Clock::time_point m_lastReport{};
		std::mutex m_mutex;
		std::condition_variable_any m_wait;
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
		const auto workers = (std::min)(workerLimit, taskCount);
		CookProgress progress(label, taskCount, workers, source);
		const auto prepareRange = [&](enki::TaskSetPartition partition, std::uint32_t) noexcept
		{
			for (auto index = partition.start; index < partition.end; ++index)
			{
				progress.Start(index);
				std::exception_ptr failure;
				try
				{
					prepare(index);
				}
				catch (...)
				{
					failure = std::current_exception();
				}
				progress.Finish(index, failure);
			}
		};
		const std::jthread watch([&progress](std::stop_token stop) { progress.Watch(stop); });
		if (workers == 1)
		{
			prepareRange({0, taskCount}, 0);
		}
		else
		{
			enki::TaskScheduler scheduler;
			StartCookWorkers(scheduler, workers - 1);
			enki::TaskSet range(taskCount, prepareRange);
			scheduler.AddTaskSetToPipe(&range);
			scheduler.WaitforTask(&range);
		}
		progress.RethrowFailure();
	}
}
