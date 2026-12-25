// One asynchronous scene load, from stored assets to an installable world state.

#pragma once

#include "Assets/Public/AssetLoadBudget.h"
#include "Assets/Public/Level/LevelDesc.h"
#include "Core/Public/Files/DirectoryReadLock.h"
#include "SceneLoading/LoadedScene.h"
#include "World/GameWorldState.h"

#include <TaskScheduler.h>

#include <atomic>
#include <exception>
#include <memory>
#include <optional>
#include <stop_token>

class SceneLoadRun final
{
public:
	SceneLoadRun(enki::TaskScheduler* io, enki::TaskScheduler* cpu, const LevelDesc& level, std::uint32_t sceneIdentity);
	~SceneLoadRun() noexcept;

	void Start();
	void Cancel() noexcept;
	bool IsSettled() const noexcept;
	std::unique_ptr<ECS::GameWorldState> TakeWorld();

private:
	void Load(bool bPrimary) noexcept;
	void LoadDescription();
	void LoadMeshRange(bool bPrimary);
	void FinishRange() noexcept;

	enki::TaskScheduler* m_io;
	enki::TaskScheduler* m_cpu;
	// LevelSession keeps the registry document stable until both workers settle.
	const LevelDesc& m_level;
	std::uint32_t m_sceneIdentity;
	std::stop_source m_cancel;
	std::optional<Files::DirectoryReadLock> m_files;
	Assets::AssetLoadBudget m_budget;
	LoadedScene m_scene;
	std::unique_ptr<ECS::GameWorldState> m_world;
	std::exception_ptr m_primaryFailure;
	std::exception_ptr m_secondaryFailure;
	enki::LambdaPinnedTask m_primary{[this] { Load(true); }};
	enki::LambdaPinnedTask m_secondary{[this] { Load(false); }};
	std::atomic<unsigned int> m_remainingRanges = 1;
};
