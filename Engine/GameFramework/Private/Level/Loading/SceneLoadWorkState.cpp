#include "PCH.h"
#include "Level/Loading/SceneLoadWorkState.h"
#include "Level/Loading/SceneObjectOverrides.h"
#include "Level/Parsing/SkySectionParser.h"

#include "Assets/Loading/SceneAssetFileReader.h"
#include "Assets/Loading/SceneAssetPayloadDecoder.h"
#include "Assets/Loading/SceneMeshDecoder.h"
#include "Core/Public/Diagnostics/Error.h"

#include <algorithm>
#include <span>
#include <utility>

namespace Assets
{
	SceneLoadWorkState::SceneLoadWorkState(const std::filesystem::path& root) :
	    Publication(root),
	    m_files{CookedAssetFileSet(Publication, AllocationBudget), CookedAssetFileSet(Publication, AllocationBudget)}
	{
	}

	void SceneLoadWorkState::PreparePackage(LevelDesc level)
	{
		Package = std::make_unique<SceneLoadPackage>();
		Package->AuthoredLightCount = level.lights.size();
		Package->Payload.lights = std::move(level.lights);
		Package->Payload.cameras.push_back({.name = "Scene Camera", .desc = level.cameraDesc});
		Package->Sky = std::move(level.sky);
		m_sceneAsset = std::move(level.sceneAsset);
		m_sceneCamera = level.sceneCamera;
		m_objectOverrides = std::move(level.objects);
		m_bImportSceneLights = level.bImportSceneLights;
	}

	void SceneLoadWorkState::ReadManifest()
	{
		m_manifest = SceneAssetFileReader::ReadManifest(m_sceneAsset, m_files[0]);
		ValidateSceneCamera(m_sceneCamera, m_manifest);
		AllocationBudget.ReserveArray<std::shared_ptr<const Mesh>>(m_manifest.meshAssetReferences.size());
		Package->Payload.meshResources.resize(m_manifest.meshAssetReferences.size());
	}

	struct MeshBatch final
	{
		std::size_t First;
		std::size_t Count;
	};

	static MeshBatch GetMeshBatch(std::size_t meshCount, std::size_t batch) noexcept
	{
		const auto split = meshCount / SceneLoadWorkState::ResourceBatchCount;
		return batch == 0 ? MeshBatch{0, split} : MeshBatch{split, meshCount - split};
	}

	void SceneLoadWorkState::ReadResources(std::size_t batch)
	{
		CookedAssetFileSet& files = m_files[batch];
		const auto references = std::span(m_manifest.meshAssetReferences);
		const auto [first, count] = GetMeshBatch(references.size(), batch);
		SceneAssetFileReader::ReadMeshes(references.subspan(first, count), files);
		if (batch == 0)
		{
			SceneAssetFileReader::ReadMetadata(m_manifest, files);
		}
	}

	void SceneLoadWorkState::DecodeResources(std::size_t batch)
	{
		CookedAssetFileSet& files = m_files[batch];
		const auto references = std::span(m_manifest.meshAssetReferences);
		const auto resources = std::span(Package->Payload.meshResources);
		const auto [first, count] = GetMeshBatch(references.size(), batch);
		DecodeMeshResources(references.subspan(first, count), files, resources.subspan(first, count));
		if (batch == 0)
		{
			SceneAssetPayloadDecoder::DecodeMetadata(m_manifest, files, m_bImportSceneLights, Package->Payload);
		}
	}

	void SceneLoadWorkState::ReleaseResources(std::size_t batch) noexcept
	{
		m_files[batch].Reset();
	}

	void SceneLoadWorkState::SelectActiveCamera()
	{
		if (m_sceneCamera == kUseLevelCamera)
		{
			return;
		}
		auto cameras = std::span(Package->Payload.cameras).subspan(1);
		if (m_sceneCamera)
		{
			cameras[*m_sceneCamera].desc = Package->Payload.cameras.front().desc;
			Package->ActiveCamera = static_cast<std::size_t>(*m_sceneCamera) + 1;
		}
		else
		{
			const auto camera = std::ranges::find_if(cameras, &SceneCameraEntry::IsPerspective);
			if (camera != cameras.end())
			{
				Package->ActiveCamera = static_cast<std::size_t>(camera - cameras.begin()) + 1;
			}
		}
	}

	void SceneLoadWorkState::PrepareInstallation()
	{
		LevelParsing::ValidateSkyTexture(Package->Sky);
		SelectActiveCamera();
		AssembleSceneMeshes(m_manifest, Package->Payload, AllocationBudget);
		ApplySceneObjectOverrides(m_objectOverrides, m_manifest, Package->Payload.meshes);
		std::ranges::sort(m_manifest.materialVariantMappings, {}, &CookedSceneMaterialVariantMappingRecord::meshAssetIndex);
		Package->Payload.materialSources = std::move(m_manifest.materialAssetReferences);
		Package->Payload.materialVariantMappings = std::move(m_manifest.materialVariantMappings);
	}
}
