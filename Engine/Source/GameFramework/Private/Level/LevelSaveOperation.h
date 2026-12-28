// Saves one level to disk without blocking the frame.

#pragma once

#include "Assets/Public/Level/LevelDesc.h"
#include "Platform/Public/Threading/LaneTask.h"

#include <exception>
#include <filesystem>

bool CanWriteLevelDocument(const std::filesystem::path& path);

class LevelSaveOperation final
{
public:
	// A null lane writes the document inside Submit.
	LevelSaveOperation(LevelDesc description, enki::TaskScheduler* ioLane);

	void Submit() { m_task.Start(0); }

	bool IsSettled() const noexcept
	{
		const bool bSettled = m_task.IsComplete();
		return bSettled;
	}

	void Accept(LevelDesc& level);

private:
	void Save() noexcept;
	void WriteSourceDocument();
	void SerializeAndReplace();

	LevelDesc m_description;
	std::exception_ptr m_failure;

	// Declared last: its destructor waits until the document is written.
	LaneTask m_task;
};
