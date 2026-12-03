#pragma once

#include "Level/Loading/SceneLoadCompletion.h"
#include "Level/Loading/SceneLoadPackage.h"
#include "Assets/Cooked/LoadedSceneManifest.h"
#include "Assets/Loaders/CookedAssetFileSet.h"
#include "Core/Public/Files/FileSetPublication.h"
#include "Level/LevelDesc.h"

#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <memory>

namespace Assets
{
	struct SceneLoadWorkState final
	{
		static constexpr std::size_t ResourceBatchCount = 2;

		explicit SceneLoadWorkState(const std::filesystem::path& root);

		void PreparePackage(LevelDesc level);
		void ReadManifest();
		void ReadResources(std::size_t batch);
		void DecodeResources(std::size_t batch);
		void ReleaseResources(std::size_t batch) noexcept;

		bool HasSceneAsset() const noexcept { return !m_level.sceneAsset.empty(); }

		void PrepareInstallation();

		Files::FileSetReadScope Publication;
		CookedAssetAllocationBudget AllocationBudget;
		std::unique_ptr<SceneLoadPackage> Package;
		std::atomic<SceneLoadStatus> Status = SceneLoadStatus::Pending;

	private:
		void SelectActiveCamera();

		LevelDesc m_level;
		LoadedSceneManifest m_manifest;
		std::array<CookedAssetFileSet, ResourceBatchCount> m_files;
	};
}
