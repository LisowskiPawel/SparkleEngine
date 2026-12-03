#pragma once

#include "Level/Loading/SceneLoadCompletion.h"

#include <cstdint>
#include <memory>
#include <optional>
#include <stop_token>

struct enkiTaskScheduler;
struct LevelDesc;

namespace Assets
{
	class SceneLoadRun;

	class SceneLoadExecutor final
	{
	public:
		SceneLoadExecutor(enkiTaskScheduler* io, enkiTaskScheduler* cpu, std::stop_token parentStop);
		~SceneLoadExecutor();

		SceneLoadExecutor(const SceneLoadExecutor&) = delete;
		SceneLoadExecutor& operator=(const SceneLoadExecutor&) = delete;

		void Start(LevelDesc level);
		void Cancel() noexcept;
		std::optional<SceneLoadCompletion> ConsumeSettled();

	private:
		enkiTaskScheduler* m_io;
		enkiTaskScheduler* m_cpu;
		std::stop_token m_parentStop;
		std::unique_ptr<SceneLoadRun> m_current;
	};
}
