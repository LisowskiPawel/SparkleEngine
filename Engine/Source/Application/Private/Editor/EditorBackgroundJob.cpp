// One editor job that runs off the game thread and reports its outcome to the console.

#include "Editor/EditorBackgroundJob.h"

#include <chrono>
#include <exception>

EditorBackgroundJob::~EditorBackgroundJob()
{
	m_stop.request_stop();
}

std::optional<ConsoleOutputRecord> EditorBackgroundJob::TakeResult()
{
	const bool bFinished = m_result.valid() && m_result.wait_for(std::chrono::seconds::zero()) == std::future_status::ready;
	if (!bFinished)
	{
		return std::nullopt;
	}

	try
	{
		return m_result.get();
	}
	catch (const std::exception& error)
	{
		const char* reason = error.what();
		return ConsoleOutputRecord::Error(reason);
	}
	catch (...)
	{
		return ConsoleOutputRecord::Error("Editor job failed with an unknown exception.");
	}
}
