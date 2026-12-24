#include "PCH.h"
#include "Level/Loading/SceneLoadRun.h"

#include "Assets/Loading/SceneAssetPayloadDecoder.h"
#include "Assets/Loading/SceneMeshDecoder.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Assets/Public/Cooked/CookedAssetPaths.h"
#include "Level/Loading/SceneObjectOverrides.h"
#include "Assets/Public/Level/LevelDocument.h"
#include "World/GameWorldState.h"

#include <span>
#include <utility>

namespace Assets
{
	SceneLoadRun::SceneLoadRun(enki::TaskScheduler* io, enki::TaskScheduler* cpu, std::stop_token parentStop, const LevelDesc& level, std::uint32_t sceneIdentity) :
	    m_io(io),
	    m_cpu(cpu),
	    m_parentStop(parentStop),
	    m_level(level),
	    m_sceneIdentity(sceneIdentity)
	{
	}

	SceneLoadRun::~SceneLoadRun() noexcept
	{
		Cancel();
		// The primary task submits the secondary before it settles.
		if (!m_primary.GetIsComplete())
		{
			m_io->WaitforTask(&m_primary);
		}
		if (!m_secondary.GetIsComplete())
		{
			m_cpu->WaitforTask(&m_secondary);
		}
	}

	static std::uint32_t LoadWorker(enki::TaskScheduler& scheduler)
	{
		const auto config = scheduler.GetConfig();
		if (config.numTaskThreadsToCreate == 0)
		{
			throw Diagnostics::Error("Scene loading requires physical native workers.");
		}
		return config.numExternalTaskThreads + 1;
	}

	void SceneLoadRun::Start()
	{
		if (!m_io && !m_cpu)
		{
			Load(true);
			return;
		}
		if (!m_io || !m_cpu)
		{
			throw Diagnostics::Error("Scene loading requires both native execution lanes or neither.");
		}
		m_primary.threadNum = LoadWorker(*m_io);
		if (!m_level.sceneAsset.empty())
		{
			m_secondary.threadNum = LoadWorker(*m_cpu);
		}
		m_io->AddPinnedTask(&m_primary);
	}

	void SceneLoadRun::AdmitSceneManifest()
	{
		const auto& cookedRoot = Filesystem::GetCookedAssetRootPath();
		m_publication.emplace(cookedRoot, m_cancel.get_token());
		const auto path = Paths::CookedSceneAsset(m_level.sceneAsset);
		m_manifest = ReadCookedSceneManifest(path, *m_publication, m_allocationBudget);
		ValidateSceneCamera(m_level.sceneCamera, m_manifest);
		const auto count = m_manifest.meshAssetReferences.size();
		m_allocationBudget.ReserveArray<std::shared_ptr<const Mesh>>(count);
		m_package.meshResources.resize(count);
	}

	void SceneLoadRun::Load(bool bPrimary) noexcept
	{
		const std::stop_callback stopWithHost(m_parentStop, [this] { Cancel(); });
		if (!m_cancel.stop_requested() && !m_level.sceneAsset.empty())
		{
			try
			{
				if (bPrimary)
				{
					AdmitSceneManifest();
					if (m_cpu)
					{
						m_remainingRanges.store(2, std::memory_order_relaxed);
						m_cpu->AddPinnedTask(&m_secondary);
					}
				}

				const auto inputs = std::span(m_manifest.meshAssetReferences);
				const auto outputs = std::span(m_package.meshResources);
				const auto split = m_cpu ? inputs.size() / 2 : inputs.size();
				const auto rangeInputs = bPrimary ? inputs.first(split) : inputs.subspan(split);
				const auto rangeOutputs = bPrimary ? outputs.first(split) : outputs.subspan(split);
				DecodeMeshResources(rangeInputs, *m_publication, m_allocationBudget, rangeOutputs);
				if (bPrimary && !m_cancel.stop_requested())
				{
					DecodeSceneResources(m_manifest, *m_publication, m_allocationBudget, m_package);
				}
			}
			catch (...)
			{
				(bPrimary ? m_primaryFailure : m_secondaryFailure) = std::current_exception();
			}
		}

		FinishRange();
	}

	void SceneLoadRun::FinishRange() noexcept
	{
		// The last worker acquires both ranges before it builds the unpublished world.
		const bool bLastRange = m_remainingRanges.fetch_sub(1, std::memory_order_acq_rel) == 1;
		if (!bLastRange || m_cancel.stop_requested())
		{
			return;
		}
		if (m_primaryFailure || m_secondaryFailure)
		{
			return;
		}
		try
		{
			LevelParsing::ValidateSkyTexture(m_level.sky);
			m_world = std::make_unique<ECS::GameWorldState>(m_level, std::move(m_manifest), std::move(m_package), m_allocationBudget, m_sceneIdentity, m_cancel.get_token());
		}
		catch (...)
		{
			m_primaryFailure = std::current_exception();
		}
	}

	void SceneLoadRun::Cancel() noexcept
	{
		m_cancel.request_stop();
	}

	bool SceneLoadRun::IsSettled() const noexcept
	{
		return m_primary.GetIsComplete() && m_secondary.GetIsComplete();
	}

	std::unique_ptr<ECS::GameWorldState> SceneLoadRun::TakeWorld()
	{
		if (const auto& failure = m_primaryFailure ? m_primaryFailure : m_secondaryFailure)
		{
			std::rethrow_exception(failure);
		}
		if (!m_world)
		{
			throw Diagnostics::Error("Scene load cancelled before publication.");
		}
		return std::move(m_world);
	}
}
