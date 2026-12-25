// Saves one level to disk without blocking the frame.

#pragma once

#include "Assets/Public/Level/LevelDesc.h"

#include <TaskScheduler.h>

#include <exception>
#include <filesystem>
#include <stop_token>

bool CanWriteLevelDocument(const std::filesystem::path& path);

class LevelSaveOperation final : private enki::IPinnedTask
{
public:
	LevelSaveOperation(LevelDesc description, enki::TaskScheduler* io);
	~LevelSaveOperation() noexcept override;

	LevelSaveOperation(const LevelSaveOperation&) = delete;
	LevelSaveOperation& operator=(const LevelSaveOperation&) = delete;

	void Submit() noexcept;

	bool IsSettled() const noexcept { return GetIsComplete(); }

	void Cancel() noexcept { m_stop.request_stop(); }

	void Accept(LevelDesc& level);

private:
	void Execute() noexcept override;
	void WriteSourceDocument();
	void SerializeAndReplace();

	LevelDesc m_description;
	enki::TaskScheduler* m_io;
	std::stop_source m_stop;
	std::exception_ptr m_failure;
};
