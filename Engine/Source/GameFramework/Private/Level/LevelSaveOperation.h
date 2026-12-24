#pragma once

#include "Assets/Public/Level/LevelDesc.h"

#include <TaskScheduler.h>

#include <exception>
#include <filesystem>
#include <stop_token>

struct LevelAsset;

bool CanWriteLevelDocument(const std::filesystem::path& path);

class LevelSaveOperation final : private enki::IPinnedTask
{
public:
	LevelSaveOperation(const LevelAsset& level, LevelDesc description, enki::TaskScheduler* io, std::stop_token parentStop);
	~LevelSaveOperation() noexcept override;

	LevelSaveOperation(const LevelSaveOperation&) = delete;
	LevelSaveOperation& operator=(const LevelSaveOperation&) = delete;

	void Submit() noexcept;

	bool IsSettled() const noexcept { return GetIsComplete(); }

	void Cancel() noexcept { m_stop.request_stop(); }

	void Accept(LevelAsset& level);

private:
	void Execute() noexcept override;
	void WriteSourceDocument();
	void SerializeAndPublish();

	LevelDesc m_description;
	std::filesystem::path m_path;
	enki::TaskScheduler* m_io;
	std::stop_source m_stop;
	std::stop_token m_parentStop;
	std::exception_ptr m_failure;
};
