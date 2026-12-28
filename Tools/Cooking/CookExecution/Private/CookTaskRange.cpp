// Runs one cook step over many items in parallel and attributes a failure to its source item.

#include "CookExecution/Public/CookTaskRange.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Strings/StringUtils.h"
#include "CookExecution/Public/CookConsole.h"

#include <algorithm>
#include <atomic>
#include <exception>
#include <format>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

void RunCookRange(
	std::string_view label,
	std::size_t count,
	const std::function<void(std::size_t)>& prepare,
	const std::function<std::filesystem::path(std::size_t)>& source,
	std::uint32_t maximumThreadCount)
{
	const bool bMissingCount = count == 0;
	if (bMissingCount)
	{
		return;
	}

	std::vector<std::string> failures(count);
	std::atomic_size_t nextItem = 0;
	std::size_t completedCount = 0;
	std::mutex progressMutex;

	const auto cookRemainingItems = [&]
	{
		for (std::size_t index = nextItem++; index < count; index = nextItem++)
		{
			std::filesystem::path path;
			try
			{
				path = source(index);
				prepare(index);

				const std::scoped_lock lock(progressMutex);
				const double percent = 100.0 * static_cast<double>(++completedCount) / static_cast<double>(count);
				const std::string name = Strings::ToNarrow(path.filename().native());
				const std::string progressMessage = std::format("({:5.1f}%) {}: {}", percent, label, name);
				CookConsole::Progress(progressMessage);
			}
			catch (const std::exception& error)
			{
				const auto item = path.empty() ? std::format("{} item {}", label, index) : Strings::ToNarrow(path.native());
				const char* reason = error.what();
				failures[index] = std::format("{}: {}", item, reason);
			}
		}
	};

	const auto reportedThreads = std::thread::hardware_concurrency();
	const std::size_t hardwareThreads = std::max(1u, reportedThreads);
	const std::size_t threadCount = std::min({hardwareThreads, count, std::size_t{maximumThreadCount}});

	std::vector<std::jthread> helpers;
	while (helpers.size() + 1 < threadCount)
	{
		helpers.emplace_back(cookRemainingItems);
	}

	// The calling thread cooks as well.
	cookRemainingItems();
	helpers.clear();

	const auto failure = std::ranges::find_if_not(failures, &std::string::empty);
	const bool bFoundFailure = failure != failures.end();
	if (bFoundFailure)
	{
		throw Diagnostics::Error(*failure);
	}
}
