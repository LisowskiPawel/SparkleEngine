#pragma once

#include "Assets/Loaders/CookedAssetFileSet.h"
#include "Core/Public/Files/FileSetPublication.h"
#include "GameFramework/Public/Assets/Cooked/CookedSceneManifest.h"
#include "Level/LevelDesc.h"
#include "Level/Loading/SceneLoadPackage.h"

#include <array>
#include <atomic>
#include <exception>
#include <memory>
#include <span>
#include <stop_token>

struct enkiTaskScheduler;
struct enkiPinnedTask;

namespace Assets
{
	// Owns one prepared scene from manifest admission to physical native settlement.
	class SceneLoadRun final
	{
	public:
		SceneLoadRun(enkiTaskScheduler* io, enkiTaskScheduler* cpu, std::stop_token parentStop, LevelDesc level);
		~SceneLoadRun() noexcept;
		void Start();
		void Cancel() noexcept;
		bool IsSettled() const noexcept;
		std::unique_ptr<SceneLoadPackage> TakePackage();

	private:
		struct ResourceRange final
		{
			SceneLoadRun& Owner;
			CookedAssetFileSet Files;
			std::span<const CookedSceneMeshAssetRef> MeshInputs{};
			std::span<std::shared_ptr<const Mesh>> MeshOutputs{};
			std::exception_ptr Failure;
			enkiPinnedTask* ReadTask = nullptr;
			enkiPinnedTask* DecodeTask = nullptr;
		};

		void PrepareRangeTasks();
		void SubmitRead(ResourceRange& range) noexcept;
		void SubmitDecode(ResourceRange& range) noexcept;
		void SubmitRemainingRead() noexcept;
		void FinishDecode(ResourceRange& range) noexcept;
		void Read(ResourceRange& range) noexcept;
		void Decode(ResourceRange& range) noexcept;
		void AdmitSceneManifest(CookedAssetFileSet& files);
		void PrepareInstallation();
		void SelectActiveCamera();
		void Join() noexcept;
		bool IsCancelled() const noexcept;
		std::exception_ptr FirstFailure() const noexcept;

		enkiTaskScheduler* m_io;
		enkiTaskScheduler* m_cpu;
		std::stop_token m_parentStop;
		std::filesystem::path m_sceneAsset;
		std::optional<std::uint32_t> m_sceneCamera;
		std::vector<LevelObjectOverride> m_objectOverrides;
		bool m_bImportSceneLights;
		Files::FileSetReadScope m_publication;
		CookedAssetAllocationBudget m_allocationBudget;
		std::unique_ptr<SceneLoadPackage> m_package;
		CookedSceneManifest m_manifest;
		std::array<ResourceRange, 2> m_ranges;
		std::atomic<unsigned int> m_remainingDecodes = 1;
		std::atomic<bool> m_bCancelled = false;
		bool m_bStarted = false;
	};
}
