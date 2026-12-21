#pragma once

#include "Assets/Public/Cooked/CookedAssetAllocationBudget.h"
#include "Assets/Public/Publication/FileSetPublication.h"
#include "Assets/Public/Cooked/CookedSceneManifest.h"
#include "Assets/Public/Level/LevelDesc.h"
#include "Level/Loading/SceneLoadPackage.h"

#include <TaskScheduler.h>

#include <array>
#include <atomic>
#include <exception>
#include <memory>
#include <optional>
#include <stop_token>

namespace Assets
{
	// Owns one prepared scene from manifest admission to physical native settlement.
	class SceneLoadRun final
	{
	public:
		SceneLoadRun(enki::TaskScheduler* io, enki::TaskScheduler* cpu, std::stop_token parentStop, const LevelDesc& level);
		~SceneLoadRun() noexcept;
		void Start();
		void Cancel() noexcept;
		bool IsSettled() const noexcept;
		std::unique_ptr<SceneLoadPackage> TakePackage();

	private:
		struct ResourceRange final : enki::IPinnedTask
		{
			ResourceRange(SceneLoadRun& owner, enki::TaskScheduler* scheduler) noexcept :
			    Owner(owner),
			    Scheduler(scheduler)
			{
			}

			void Execute() noexcept override { Owner.Load(*this); }

			void Submit() noexcept;

			SceneLoadRun& Owner;
			enki::TaskScheduler* Scheduler;
			std::exception_ptr Failure;
		};

		void PrepareRangeTasks();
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
