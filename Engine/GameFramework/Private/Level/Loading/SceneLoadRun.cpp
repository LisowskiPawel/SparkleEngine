#include "PCH.h"
#include "Level/Loading/SceneLoadRun.h"

#include "Assets/Loaders/SceneManifestLoader.h"
#include "Assets/Loading/SceneAssetPayloadDecoder.h"
#include "Assets/Loading/SceneMeshDecoder.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Assets/Public/Cooked/CookedAssetPaths.h"
#include "Level/Loading/SceneObjectOverrides.h"
#include "Assets/Public/Level/LevelDocument.h"

#include <algorithm>
#include <span>
#include <utility>

namespace Assets
{
	SceneLoadRun::SceneLoadRun(enkiTaskScheduler* io, enkiTaskScheduler* cpu, std::stop_token parentStop, LevelDesc level) :
	    m_parentStop(parentStop),
	    m_sceneAsset(std::move(level.sceneAsset)),
	    m_sceneCamera(level.sceneCamera),
	    m_objectOverrides(std::move(level.objects)),
	    m_bImportSceneLights(level.bImportSceneLights),
	    m_publication(Filesystem::GetCookedAssetRootPath()),
	    m_files(m_publication, m_allocationBudget, m_cancel.get_token()),
	    m_package(std::make_unique<SceneLoadPackage>()),
	    m_ranges{{
	        {.Owner = *this, .Scheduler = io},
	        {.Owner = *this, .Scheduler = cpu},
	    }}
	{
		m_package->authoredLightCount = level.lights.size();
		m_package->lights = std::move(level.lights);
		m_package->cameras.push_back({.name = "Scene Camera", .desc = level.cameraDesc});
		m_package->sky = std::move(level.sky);
	}

	void SceneLoadRun::Start()
	{
		PrepareRangeTasks();
		m_bStarted = true;

		Submit(m_ranges.front());
	}

	void SceneLoadRun::AdmitSceneManifest()
	{
		m_manifest = SceneManifestLoader::Read(m_sceneAsset, m_files);
		ValidateSceneCamera(m_sceneCamera, m_manifest);
		const auto count = m_manifest.meshAssetReferences.size();
		m_allocationBudget.ReserveArray<std::shared_ptr<const Mesh>>(count);
		m_package->meshResources.resize(count);
	}

	void SceneLoadRun::Load(ResourceRange& range) noexcept
	{
		if (!IsCancelled() && !m_sceneAsset.empty())
		{
			try
			{
				const bool bFirstRange = &range == &m_ranges.front();
				if (bFirstRange)
				{
					AdmitSceneManifest();
					m_remainingRanges.store(static_cast<unsigned int>(m_ranges.size()), std::memory_order_relaxed);
					Submit(m_ranges.back());
				}

				const auto inputs = std::span(m_manifest.meshAssetReferences);
				const auto outputs = std::span(m_package->meshResources);
				const auto split = inputs.size() / m_ranges.size();
				const auto rangeInputs = bFirstRange ? inputs.first(split) : inputs.subspan(split);
				const auto rangeOutputs = bFirstRange ? outputs.first(split) : outputs.subspan(split);
				DecodeMeshResources(rangeInputs, m_files, rangeOutputs);
				if (bFirstRange && !IsCancelled())
				{
					SceneAssetPayloadDecoder::DecodeMetadata(m_manifest, m_files, m_bImportSceneLights, *m_package);
				}
			}
			catch (...)
			{
				range.Failure = std::current_exception();
			}
		}

		FinishRange(range);
	}

	void SceneLoadRun::SelectActiveCamera()
	{
		if (m_sceneCamera == kUseLevelCamera)
		{
			return;
		}
		auto cameras = std::span(m_package->cameras).subspan(1);
		if (m_sceneCamera)
		{
			cameras[*m_sceneCamera].desc = m_package->cameras.front().desc;
			m_package->activeCamera = static_cast<std::size_t>(*m_sceneCamera) + 1;
		}
		else if (!cameras.empty())
		{
			m_package->activeCamera = 1;
		}
	}

	void SceneLoadRun::PrepareInstallation()
	{
		LevelParsing::ValidateSkyTexture(m_package->sky);
		SelectActiveCamera();
		AssembleSceneMeshes(m_manifest, *m_package, m_allocationBudget);
		ApplySceneObjectOverrides(m_objectOverrides, m_manifest, m_package->meshes);
		std::ranges::sort(m_manifest.materialVariantMappings, {}, &CookedSceneMaterialVariantMappingRecord::meshAssetIndex);
		m_package->materialSources = std::move(m_manifest.materialAssetReferences);
		m_package->materialVariantMappings = std::move(m_manifest.materialVariantMappings);
	}

	void SceneLoadRun::Cancel() noexcept
	{
		m_cancel.request_stop();
	}

	bool SceneLoadRun::IsCancelled() const noexcept
	{
		return m_cancel.stop_requested() || m_parentStop.stop_requested();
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
