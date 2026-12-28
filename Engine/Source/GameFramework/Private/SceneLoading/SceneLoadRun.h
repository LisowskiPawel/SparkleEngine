// One asynchronous scene load, from stored assets to an installable world state.

#pragma once

#include "Assets/Public/Level/LevelDesc.h"
#include "Platform/Public/Threading/LaneTask.h"
#include "World/GameWorldState.h"

#include <exception>
#include <memory>
#include <stop_token>

class SceneLoadRun final
{
public:
	// A null lane loads inside Start.
	SceneLoadRun(enki::TaskScheduler* ioLane, const LevelDesc& level, std::uint32_t sceneIdentity);

	// Cancels the load and waits for its worker to settle.
	~SceneLoadRun() noexcept;

	// A load blocks on files, so it runs on a lane worker and never on a thread that waits on the lane.
	void Start() { m_task.Start(0); }

	void Cancel() noexcept { m_cancel.request_stop(); }

	bool IsSettled() const noexcept
	{
		const bool bSettled = m_task.IsComplete();
		return bSettled;
	}

	// Rethrows the load's failure; a cancelled load has no world.
	std::unique_ptr<GameWorldState> TakeWorld();

private:
	void Load() noexcept;
	void BuildWorld();

	enki::TaskScheduler* m_ioLane;

	// LevelSession keeps the registry document stable until the worker settles.
	const LevelDesc& m_level;
	std::uint32_t m_sceneIdentity;
	std::stop_source m_cancel;
	std::unique_ptr<GameWorldState> m_world;
	std::exception_ptr m_failure;

	// Declared last so the worker settles before the state above is destroyed.
	LaneTask m_task;
};
