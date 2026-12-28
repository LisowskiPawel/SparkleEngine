// One editor job that runs off the game thread and reports its outcome to the console.

#pragma once

#include "Editor/Public/Console/ConsoleOutputRecord.h"

#include <future>
#include <optional>
#include <stop_token>
#include <utility>

class EditorBackgroundJob final
{
public:
	// Asks a running job to stop, then waits for it.
	~EditorBackgroundJob();

	bool IsRunning() const noexcept
	{
		const bool bRunning = m_result.valid();
		return bRunning;
	}

	std::stop_token GetStopToken() const noexcept
	{
		auto stopToken = m_stop.get_token();
		return stopToken;
	}

	void Track(std::future<ConsoleOutputRecord> result) noexcept { m_result = std::move(result); }

	// Returns the record of a finished job; a job that threw reports its exception as an error record.
	std::optional<ConsoleOutputRecord> TakeResult();

private:
	std::stop_source m_stop;
	std::future<ConsoleOutputRecord> m_result;
};
