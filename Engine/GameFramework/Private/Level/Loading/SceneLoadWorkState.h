#pragma once

#include "Level/Loading/SceneLoadCompletion.h"
#include "Level/Loading/SceneLoadPackage.h"
#include "Assets/Cooked/LoadedSceneManifest.h"
#include "Assets/Loaders/CookedAssetFileSet.h"
#include "Core/Public/Files/FileSetPublication.h"

#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <memory>
#include <vector>

class Mesh;

namespace Assets
{
	struct SceneLoadWorkState final
	{
		static constexpr std::size_t ResourceBatchCount = 2;

		explicit SceneLoadWorkState(const std::filesystem::path& root);

		void PreparePackage(std::uint64_t requestId, std::uint64_t worldGeneration, std::uint64_t documentGeneration, LevelDesc level);
		void ReadManifest();
		void ReadResources(std::size_t batch);
		void DecodeResources(std::size_t batch);
		void ReleaseResources(std::size_t batch) noexcept;
		void AssemblePayload();

		Files::FileSetReadScope Publication;
		CookedAssetAllocationBudget AllocationBudget;
		std::unique_ptr<SceneLoadPackage> Package;
		std::atomic<SceneLoadStatus> Status = SceneLoadStatus::Pending;

	private:
		LoadedSceneManifest m_manifest;
		std::array<CookedAssetFileSet, ResourceBatchCount> m_files;
		std::vector<std::shared_ptr<const Mesh>> m_meshes;
	};
}
