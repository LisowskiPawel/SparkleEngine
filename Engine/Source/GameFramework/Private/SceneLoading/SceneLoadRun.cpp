// One asynchronous scene load, from stored assets to an installable world state.

#include "PCH.h"
#include "SceneLoading/SceneLoadRun.h"

#include "Assets/Public/Cooked/CookedAssetPaths.h"
#include "Assets/Public/Level/LevelDocument.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Level/LevelSceneOverrides.h"
#include "SceneLoading/SceneResourceLoader.h"

#include <span>
#include <utility>

SceneLoadRun::SceneLoadRun(enki::TaskScheduler* io, enki::TaskScheduler* cpu, const LevelDesc& level, std::uint32_t sceneIdentity) :
    m_io(io),
    m_cpu(cpu),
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

static std::uint32_t GetLoadWorker(enki::TaskScheduler& scheduler)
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

	m_primary.threadNum = GetLoadWorker(*m_io);
	if (!m_level.sceneAsset.empty())
	{
		m_secondary.threadNum = GetLoadWorker(*m_cpu);
	}
	m_io->AddPinnedTask(&m_primary);
}

void SceneLoadRun::LoadDescription()
{
	const auto& cookedRoot = Filesystem::GetCookedAssetRootPath();
	m_files.emplace(cookedRoot, m_cancel.get_token());
	m_scene.description = LoadSceneDescription(*m_files, m_level.sceneAsset, m_budget);
	ValidateSceneCamera(m_level, m_scene.description);

	const auto meshCount = m_scene.description.meshAssetReferences.size();
	m_budget.Reserve(meshCount, sizeof(std::shared_ptr<const Mesh>));
	m_scene.meshes.resize(meshCount);
}

// The primary worker loads the first half of the meshes and the secondary the rest; without workers one call loads all.
void SceneLoadRun::LoadMeshRange(bool bPrimary)
{
	const auto references = std::span<const SceneMeshReference>(m_scene.description.meshAssetReferences);
	const auto meshes = std::span(m_scene.meshes);
	const auto split = m_cpu ? references.size() / 2 : references.size();
	const auto rangeReferences = bPrimary ? references.first(split) : references.subspan(split);
	const auto rangeMeshes = bPrimary ? meshes.first(split) : meshes.subspan(split);
	LoadSceneMeshes(*m_files, m_budget, rangeReferences, rangeMeshes);
}

void SceneLoadRun::Load(bool bPrimary) noexcept
{
	if (!m_cancel.stop_requested() && !m_level.sceneAsset.empty())
	{
		try
		{
			if (bPrimary)
			{
				LoadDescription();
				if (m_cpu)
				{
					m_remainingRanges.store(2, std::memory_order_relaxed);
					m_cpu->AddPinnedTask(&m_secondary);
				}
			}

			LoadMeshRange(bPrimary);
			if (bPrimary && !m_cancel.stop_requested())
			{
				LoadSceneResources(*m_files, m_budget, m_scene);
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
	// The last worker to finish owns both ranges and builds the world state.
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
		m_world = std::make_unique<ECS::GameWorldState>(m_level, std::move(m_scene), m_budget, m_sceneIdentity, m_cancel.get_token());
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
		throw Diagnostics::Error("Scene load cancelled before the world was built.");
	}

	return std::move(m_world);
}
