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

	bool IsRunning() const noexcept { return m_result.valid(); }

	std::stop_token GetStopToken() const noexcept { return m_stop.get_token(); }

	void Track(std::future<ConsoleOutputRecord> result) noexcept { m_result = std::move(result); }

	// Returns the record of a finished job; a job that threw reports its exception as an error record.
	std::optional<ConsoleOutputRecord> TakeResult();

private:
	std::stop_source m_stop;
	std::future<ConsoleOutputRecord> m_result;
};
