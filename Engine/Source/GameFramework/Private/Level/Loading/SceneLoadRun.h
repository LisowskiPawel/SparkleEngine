#pragma once

#include "Assets/Public/Cooked/CookedAssetAllocationBudget.h"
#include "Assets/Public/Publication/FileSetPublication.h"
#include "Assets/Public/Cooked/CookedSceneManifest.h"
#include "Assets/Public/Level/LevelDesc.h"
#include "Level/Loading/SceneLoadPackage.h"

#include <TaskScheduler.h>

#include <atomic>
#include <exception>
#include <memory>
#include <optional>
#include <stop_token>

namespace ECS
{
	class GameWorldState;
}

namespace Assets
{
	// Owns one prepared scene from manifest admission to physical native settlement.
	class SceneLoadRun final
	{
	public:
		SceneLoadRun(enki::TaskScheduler* io, enki::TaskScheduler* cpu, std::stop_token parentStop, const LevelDesc& level, std::uint32_t sceneIdentity);
		~SceneLoadRun() noexcept;
		void Start();
		void Cancel() noexcept;
		bool IsSettled() const noexcept;
		std::unique_ptr<ECS::GameWorldState> TakeWorld();

	private:
		void Load(bool bPrimary) noexcept;
		void FinishRange() noexcept;
		void AdmitSceneManifest();

		enki::TaskScheduler* m_io;
		enki::TaskScheduler* m_cpu;
		std::stop_token m_parentStop;
		// LevelSession keeps the registry document stable until both workers settle.
		const LevelDesc& m_level;
		std::uint32_t m_sceneIdentity;
		std::stop_source m_cancel;
		std::optional<Files::FileSetReadScope> m_publication;
		CookedAssetAllocationBudget m_allocationBudget;
		SceneLoadPackage m_package;
		CookedSceneManifest m_manifest;
		std::unique_ptr<ECS::GameWorldState> m_world;
		std::exception_ptr m_primaryFailure;
		std::exception_ptr m_secondaryFailure;
		enki::LambdaPinnedTask m_primary{[this] { Load(true); }};
		enki::LambdaPinnedTask m_secondary{[this] { Load(false); }};
		std::atomic<unsigned int> m_remainingRanges = 1;
	};
}
