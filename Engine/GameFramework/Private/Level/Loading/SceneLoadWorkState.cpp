#include "PCH.h"
#include "Level/Loading/SceneLoadWorkState.h"

#include "Assets/Loading/SceneAssetFileReader.h"
#include "Assets/Loading/SceneAssetPayloadDecoder.h"
#include "Assets/Loading/SceneMeshDecoder.h"
#include "Core/Public/Diagnostics/Error.h"

#include <span>
#include <utility>

namespace Assets
{
	SceneLoadWorkState::SceneLoadWorkState(const std::filesystem::path& root) :
	    Publication(root),
	    m_files{CookedAssetFileSet(Publication, AllocationBudget), CookedAssetFileSet(Publication, AllocationBudget)}
	{
	}

	void SceneLoadWorkState::PreparePackage(std::uint64_t requestId, std::uint64_t worldGeneration, std::uint64_t documentGeneration, LevelDesc level)
	{
		Package = std::make_unique<SceneLoadPackage>();
		Package->RequestId = requestId;
		Package->WorldGeneration = worldGeneration;
		Package->DocumentGeneration = documentGeneration;
		Package->Level = std::move(level);
	}

	void SceneLoadWorkState::ReadManifest()
	{
		m_manifest = SceneAssetFileReader::ReadManifest(Package->Level.sceneAsset, m_files[0]);
		AllocationBudget.ReserveArray<std::shared_ptr<const Mesh>>(m_manifest.meshAssetReferences.size());
		m_meshes.resize(m_manifest.meshAssetReferences.size());
	}

	template <typename T> static std::span<T> ResourceBatch(std::span<T> entries, std::size_t batch)
	{
		const auto split = entries.size() / SceneLoadWorkState::ResourceBatchCount;
		return batch == 0 ? entries.first(split) : entries.subspan(split);
	}

	void SceneLoadWorkState::ReadResources(std::size_t batch)
	{
		CookedAssetFileSet& files = m_files[batch];
		SceneAssetFileReader::ReadMeshes(ResourceBatch(std::span<const CookedSceneMeshAssetRef>(m_manifest.meshAssetReferences), batch), files);
		if (batch == 0)
		{
			SceneAssetFileReader::ReadMetadata(m_manifest, files);
		}
	}

	void SceneLoadWorkState::DecodeResources(std::size_t batch)
	{
		CookedAssetFileSet& files = m_files[batch];
		const auto references = ResourceBatch(std::span<const CookedSceneMeshAssetRef>(m_manifest.meshAssetReferences), batch);
		DecodeMeshResources(references, files, ResourceBatch(std::span(m_meshes), batch));
		if (batch == 0)
		{
			SceneAssetPayloadDecoder::DecodeMetadata(m_manifest, files, Package->Payload);
		}
	}

	void SceneLoadWorkState::ReleaseResources(std::size_t batch) noexcept
	{
		m_files[batch].Reset();
	}

	void SceneLoadWorkState::AssemblePayload()
	{
		AssembleSceneMeshes(m_manifest, m_meshes, Package->Payload, AllocationBudget);
	}
}
