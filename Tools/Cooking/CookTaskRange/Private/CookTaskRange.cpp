#include "CookTaskRange.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Strings/StringUtils.h"
#include "ToolConsole.h"

#include <TaskScheduler_c.h>
#include <algorithm>
#include <chrono>
#include <condition_variable>
#include <exception>
#include <format>
#include <limits>
#include <memory>
#include <mutex>
#include <new>
#include <optional>
#include <thread>
#include <vector>

namespace Cooking
{
	std::uint32_t CookWorkerCount() noexcept
	{
		const auto hardwareThreads = std::max(1u, std::thread::hardware_concurrency());
		return std::clamp(hardwareThreads - 1, 1u, 4u);
	}

	class CookProgress final
	{
	public:
		CookProgress(std::string_view label, std::size_t total, std::uint32_t workers, const std::function<const std::filesystem::path&(std::size_t)>& source) :
		    m_label(label),
		    m_total(total),
		    m_reportEvery(1 + (total - 1) / 10),
		    m_source(source)
		{
			m_active.reserve(std::min<std::size_t>(workers, total));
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

		void Finish(std::size_t index, bool bSucceeded)
		{
			const std::scoped_lock lock(m_mutex);
			std::erase_if(m_active, [index](const ActiveItem& item) { return item.index == index; });
			++m_settled;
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
		std::size_t m_total;
		std::size_t m_reportEvery;
		const std::function<const std::filesystem::path&(std::size_t)>& m_source;
		std::vector<ActiveItem> m_active;
		std::size_t m_completed = 0;
		std::size_t m_settled = 0;
		std::size_t m_lastReportedCount = 0;
		Clock::time_point m_lastReport{};
		std::mutex m_mutex;
		std::condition_variable_any m_wait;
	};

	struct CookWork final
	{
		const std::function<void(std::size_t)>& Prepare;
		std::vector<std::exception_ptr> Failures;
		CookProgress& Progress;
	};

	static void PrepareRange(std::uint32_t begin, std::uint32_t end, std::uint32_t, void* context) noexcept
	{
		auto& work = *static_cast<CookWork*>(context);
		for (auto index = begin; index < end; ++index)
		{
			work.Progress.Start(index);
			try
			{
				work.Prepare(index);
			}
			catch (...)
			{
				work.Failures[index] = std::current_exception();
			}
			work.Progress.Finish(index, !work.Failures[index]);
		}
	}

	static void PrepareParallel(std::uint32_t taskCount, std::uint32_t workers, CookWork& work)
	{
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
		std::unique_ptr<enkiTaskSet, decltype(deleteRange)> range(enkiCreateTaskSet(scheduler.get(), PrepareRange), deleteRange);
		if (!range)
		{
			throw std::bad_alloc();
		}
		enkiSetParamsTaskSet(range.get(), {&work, taskCount, 1, 0});
		enkiAddTaskSet(scheduler.get(), range.get());
		enkiWaitForTaskSet(scheduler.get(), range.get());
	}

	static void PrepareCookItems(std::uint32_t count, std::uint32_t workers, CookWork& work)
	{
		const std::jthread watch([&progress = work.Progress](std::stop_token stop) { progress.Watch(stop); });
		const bool bSerial = workers == 1 || count == 1;
		if (bSerial)
		{
			PrepareRange(0, count, 0, &work);
		}
		else
		{
			PrepareParallel(count, workers, work);
		}
	}

	static void RethrowFirstCookFailure(const std::vector<std::exception_ptr>& failures, const std::function<const std::filesystem::path&(std::size_t)>& source)
	{
		const auto first = std::ranges::find_if(failures, [](const auto& error) { return error != nullptr; });
		if (first == failures.end())
		{
			return;
		}
		const auto index = static_cast<std::size_t>(first - failures.begin());
		const auto path = Strings::ToNarrow(source(index).wstring());
		try
		{
			std::rethrow_exception(*first);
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

	void RunCookRange(
	    std::string_view label,
	    std::size_t count,
	    std::uint32_t workers,
	    const std::function<void(std::size_t)>& prepare,
	    const std::function<const std::filesystem::path&(std::size_t)>& source)
	{
		if (count > (std::numeric_limits<std::uint32_t>::max)())
		{
			throw Diagnostics::Error("Cook item count exceeds task capacity.");
		}
		if (count == 0)
		{
			return;
		}

		CookProgress progress(label, count, workers, source);
		CookWork work{prepare, std::vector<std::exception_ptr>(count), progress};
		PrepareCookItems(static_cast<std::uint32_t>(count), workers, work);
		RethrowFirstCookFailure(work.Failures, source);
	}
}
