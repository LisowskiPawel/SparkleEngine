#pragma once

#include "Level/LevelDesc.h"

#include <exception>
#include <filesystem>
#include <stop_token>

class LevelAsset;
struct enkiTaskScheduler;
struct enkiPinnedTask;

bool HasLevelAuthoringWorkspace();

class LevelSaveOperation final
{
public:
	LevelSaveOperation(const LevelAsset& level, LevelDesc description, enkiTaskScheduler* io, std::stop_token parentStop);
	~LevelSaveOperation() noexcept;

	LevelSaveOperation(const LevelSaveOperation&) = delete;
	LevelSaveOperation& operator=(const LevelSaveOperation&) = delete;

	void Submit() noexcept;
	bool IsSettled() const noexcept;
	void Cancel() noexcept;
	void Wait() noexcept;
	void Accept(LevelAsset& level);

private:
	static void Run(void* argument) noexcept;
	void WriteSourceDocument();
	void SerializeAndPublish();

	LevelDesc m_description;
	std::filesystem::path m_path;
	enkiTaskScheduler* m_io;
	enkiPinnedTask* m_task = nullptr;
	std::stop_source m_stop;
	std::stop_token m_parentStop;
	std::exception_ptr m_failure;
};
