#pragma once

#include "Assets/Public/Cooked/CookedAssetAllocationBudget.h"
#include "Assets/Public/Publication/FileSetPublication.h"
#include "Assets/Public/Cooked/CookedSceneManifest.h"
#include "Assets/Public/Level/LevelDesc.h"
#include "Level/Loading/SceneLoadPackage.h"

#include <array>
#include <atomic>
#include <exception>
#include <memory>
#include <optional>
#include <stop_token>

struct enkiTaskScheduler;
struct enkiPinnedTask;

namespace Assets
{
	// Owns one prepared scene from manifest admission to physical native settlement.
	class SceneLoadRun final
	{
	public:
		SceneLoadRun(enkiTaskScheduler* io, enkiTaskScheduler* cpu, std::stop_token parentStop, const LevelDesc& level);
		~SceneLoadRun() noexcept;
		void Start();
		void Cancel() noexcept;
		bool IsSettled() const noexcept;
		std::unique_ptr<SceneLoadPackage> TakePackage();

	private:
		struct ResourceRange final
		{
			SceneLoadRun& Owner;
			enkiTaskScheduler* Scheduler;
			std::exception_ptr Failure;
			enkiPinnedTask* Task = nullptr;
		};

		void PrepareRangeTasks();
		void Submit(ResourceRange& range) noexcept;
		void Load(ResourceRange& range) noexcept;
		void FinishRange(ResourceRange& range) noexcept;
		void AdmitSceneManifest();
		void PrepareInstallation();
		void SelectActiveCamera();
		bool IsCancelled() const noexcept;
		std::exception_ptr FirstFailure() const noexcept;

		std::stop_token m_parentStop;
		// LevelSession keeps the registry document stable until both workers settle.
		const LevelDesc& m_level;
		std::stop_source m_cancel;
		std::optional<Files::FileSetReadScope> m_publication;
		CookedAssetAllocationBudget m_allocationBudget;
		std::unique_ptr<SceneLoadPackage> m_package;
		CookedSceneManifest m_manifest;
		std::array<ResourceRange, 2> m_ranges;
		std::atomic<unsigned int> m_remainingRanges = 1;
		bool m_bStarted = false;
	};
}
