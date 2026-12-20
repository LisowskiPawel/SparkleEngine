#pragma once

#include "Assets/Public/Level/LevelDesc.h"

#include <exception>
#include <filesystem>
#include <memory>
#include <stop_token>

struct LevelAsset;

namespace enki
{
	class TaskScheduler;
	class LambdaPinnedTask;
}

bool HasLevelAuthoringWorkspace();

class LevelSaveOperation final
{
public:
	LevelSaveOperation(const LevelAsset& level, LevelDesc description, enki::TaskScheduler* io, std::stop_token parentStop);
	~LevelSaveOperation() noexcept;

	LevelSaveOperation(const LevelSaveOperation&) = delete;
	LevelSaveOperation& operator=(const LevelSaveOperation&) = delete;

	void Submit() noexcept;
	bool IsSettled() const noexcept;
	void Cancel() noexcept;
	void Accept(LevelAsset& level);

private:
	void Run() noexcept;
	void WriteSourceDocument();
	void SerializeAndPublish();

	LevelDesc m_description;
	std::filesystem::path m_path;
	enki::TaskScheduler* m_io;
	std::unique_ptr<enki::LambdaPinnedTask> m_task;
	std::stop_source m_stop;
	std::stop_token m_parentStop;
	std::exception_ptr m_failure;
};
