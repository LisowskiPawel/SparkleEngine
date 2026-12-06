#include "PCH.h"
#include "Level/Loading/SceneLoadRun.h"

#include "Assets/Loading/SceneAssetFileReader.h"
#include "Assets/Loading/SceneAssetPayloadDecoder.h"
#include "Assets/Loading/SceneMeshDecoder.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Paths/CookedAssetPaths.h"
#include "Level/Loading/SceneObjectOverrides.h"
#include "Level/Parsing/SkySectionParser.h"

#include <algorithm>
#include <utility>

namespace Assets
{
	SceneLoadRun::SceneLoadRun(enkiTaskScheduler* io, enkiTaskScheduler* cpu, std::stop_token parentStop, LevelDesc level) :
	    m_io(io),
	    m_cpu(cpu),
	    m_parentStop(parentStop),
	    m_sceneAsset(std::move(level.sceneAsset)),
	    m_sceneCamera(level.sceneCamera),
	    m_objectOverrides(std::move(level.objects)),
	    m_bImportSceneLights(level.bImportSceneLights),
	    m_publication(Filesystem::GetCookedAssetRootPath()),
	    m_package(std::make_unique<SceneLoadPackage>()),
	    m_ranges{{
	        {.Owner = *this, .Files = CookedAssetFileSet(m_publication, m_allocationBudget)},
	        {.Owner = *this, .Files = CookedAssetFileSet(m_publication, m_allocationBudget)},
	    }}
	{
		m_package->AuthoredLightCount = level.lights.size();
		m_package->Payload.lights = std::move(level.lights);
		m_package->Payload.cameras.push_back({.name = "Scene Camera", .desc = level.cameraDesc});
		m_package->Sky = std::move(level.sky);
	}

	void SceneLoadRun::Start()
	{
		PrepareRangeTasks();
		m_bStarted = true;

		auto& first = m_ranges.front();
		if (m_sceneAsset.empty())
		{
			SubmitDecode(first);
		}
		else
		{
			SubmitRead(first);
		}
	}

	void SceneLoadRun::AdmitSceneManifest(CookedAssetFileSet& files)
	{
		m_manifest = SceneAssetFileReader::ReadManifest(m_sceneAsset, files);
		ValidateSceneCamera(m_sceneCamera, m_manifest);
		const auto inputs = std::span(m_manifest.meshAssetReferences);
		m_allocationBudget.ReserveArray<std::shared_ptr<const Mesh>>(inputs.size());
		auto& resources = m_package->Payload.meshResources;
		resources.resize(inputs.size());

		const auto outputs = std::span(resources);
		const auto split = inputs.size() / m_ranges.size();
		m_ranges.front().MeshInputs = inputs.first(split);
		m_ranges.front().MeshOutputs = outputs.first(split);
		m_ranges.back().MeshInputs = inputs.subspan(split);
		m_ranges.back().MeshOutputs = outputs.subspan(split);
	}

	void SceneLoadRun::Read(ResourceRange& range) noexcept
	{
		if (!IsCancelled())
		{
			try
			{
				const bool bFirstRange = &range == &m_ranges.front();
				if (bFirstRange)
				{
					AdmitSceneManifest(range.Files);
					SubmitRemainingRead();
				}
				SceneAssetFileReader::ReadMeshes(range.MeshInputs, range.Files);
				if (bFirstRange)
				{
					SceneAssetFileReader::ReadMetadata(m_manifest, range.Files);
				}
			}
			catch (...)
			{
				range.Failure = std::current_exception();
			}
		}

		SubmitDecode(range);
	}

	void SceneLoadRun::Decode(ResourceRange& range) noexcept
	{
		if (!IsCancelled() && !range.Failure && !m_sceneAsset.empty())
		{
			try
			{
				DecodeMeshResources(range.MeshInputs, range.Files, range.MeshOutputs);
				if (&range == &m_ranges.front())
				{
					SceneAssetPayloadDecoder::DecodeMetadata(m_manifest, range.Files, m_bImportSceneLights, m_package->Payload);
				}
			}
			catch (...)
			{
				range.Failure = std::current_exception();
			}
		}

		FinishDecode(range);
	}

	void SceneLoadRun::SelectActiveCamera()
	{
		if (m_sceneCamera == kUseLevelCamera)
		{
			return;
		}
		auto cameras = std::span(m_package->Payload.cameras).subspan(1);
		if (m_sceneCamera)
		{
			cameras[*m_sceneCamera].desc = m_package->Payload.cameras.front().desc;
			m_package->ActiveCamera = static_cast<std::size_t>(*m_sceneCamera) + 1;
		}
		else if (!cameras.empty())
		{
			m_package->ActiveCamera = 1;
		}
	}

	void SceneLoadRun::PrepareInstallation()
	{
		LevelParsing::ValidateSkyTexture(m_package->Sky);
		SelectActiveCamera();
		AssembleSceneMeshes(m_manifest, m_package->Payload, m_allocationBudget);
		ApplySceneObjectOverrides(m_objectOverrides, m_manifest, m_package->Payload.meshes);
		std::ranges::sort(m_manifest.materialVariantMappings, {}, &CookedSceneMaterialVariantMappingRecord::meshAssetIndex);
		m_package->Payload.materialSources = std::move(m_manifest.materialAssetReferences);
		m_package->Payload.materialVariantMappings = std::move(m_manifest.materialVariantMappings);
	}

	void SceneLoadRun::Cancel() noexcept
	{
		m_bCancelled.store(true, std::memory_order_relaxed);
	}

	bool SceneLoadRun::IsCancelled() const noexcept
	{
		return m_bCancelled.load(std::memory_order_relaxed) || m_parentStop.stop_requested();
	}

	std::exception_ptr SceneLoadRun::FirstFailure() const noexcept
	{
		for (const auto& range : m_ranges)
		{
			if (range.Failure)
			{
				return range.Failure;
			}
		}
		return {};
	}

	std::unique_ptr<SceneLoadPackage> SceneLoadRun::TakePackage()
	{
		if (!IsSettled())
		{
			throw Diagnostics::Error("Scene installation requires settled load tasks.");
		}
		if (const auto failure = FirstFailure())
		{
			std::rethrow_exception(failure);
		}
		if (IsCancelled())
		{
			throw Diagnostics::Error("Scene load cancelled.");
		}
		return std::move(m_package);
	}
}
