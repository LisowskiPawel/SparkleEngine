#include "World/GameWorldState.h"

#include "World/ECS/Components/RenderingComponents.h"
#include "World/ECS/Components/TransformComponents.h"
#include "World/Loading/LevelInstallation.h"

#include "World/WorldTransformConversion.h"

#include <algorithm>

namespace ECS
{
	GameWorldState::GameWorldState()
	{
		m_dirtyTransforms.reserve(MaximumPendingChanges);
		m_pendingChanges.reserve(MaximumPendingChanges);
	}

	GameWorldState::~GameWorldState() noexcept = default;

	void GameWorldState::MarkTransformDirty(EntityId entity) noexcept
	{
		if (!entity.IsValid())
		{
			return;
		}
		if (m_dirtyTransforms.size() < m_dirtyTransforms.capacity())
		{
			m_dirtyTransforms.push_back(entity);
		}
		else
		{
			m_bEvaluateAllTransforms = true;
		}
	}

	void GameWorldState::RecordChange(EntityId entity) noexcept
	{
		if (!entity.IsValid())
		{
			return;
		}
		if (m_pendingChanges.size() < MaximumPendingChanges)
		{
			m_pendingChanges.push_back(entity);
			return;
		}
		m_bRebuildCameraRows |= m_registry.Get<Camera>(entity) != nullptr;
		m_bRebuildLightRows |= m_registry.Get<Light>(entity) != nullptr;
		m_bRebuildMeshRows |= m_registry.Get<MeshInstance>(entity) != nullptr;
	}

	void GameWorldState::WriteSkyEnvironment(std::optional<SkyEnvironment> environment) noexcept
	{
		m_skyEnvironment = std::move(environment);
		m_bSkyChanged = true;
	}

	void GameWorldState::CommitDerivedStateAndPublish()
	{
		EvaluateTransforms(PrepareDirtyTransforms());
		m_dirtyTransforms.clear();
		m_bEvaluateAllTransforms = false;
		PublishPendingChanges();
	}

	void GameWorldState::EvaluateTransforms(std::span<const EntityId> entities) noexcept
	{
		for (EntityId entity : entities)
		{
			if (auto* world = m_registry.GetMutable<WorldTransform>(entity))
			{
				*world = WorldTransformConversion::BuildWorld(*m_registry.Get<LocalTransform>(entity));
			}
		}
	}

	std::span<const EntityId> GameWorldState::PrepareDirtyTransforms()
	{
		if (m_bEvaluateAllTransforms)
		{
			return m_registry.GetStorage<LocalTransform>().GetEntities();
		}
		std::sort(m_dirtyTransforms.begin(), m_dirtyTransforms.end());
		const auto uniqueEnd = std::unique(m_dirtyTransforms.begin(), m_dirtyTransforms.end());
		m_dirtyTransforms.erase(uniqueEnd, m_dirtyTransforms.end());
		return m_dirtyTransforms;
	}

	void GameWorldState::PublishPendingChanges()
	{
		const bool bHasChanges = !m_pendingChanges.empty() || m_bSkyChanged;
		if (!bHasChanges && m_publishedReadView.load(std::memory_order_relaxed))
		{
			return;
		}
		std::sort(m_pendingChanges.begin(), m_pendingChanges.end());
		const auto uniqueEnd = std::unique(m_pendingChanges.begin(), m_pendingChanges.end());
		m_pendingChanges.erase(uniqueEnd, m_pendingChanges.end());
		PublishReadView(m_pendingChanges);
		m_pendingChanges.clear();
		m_bRebuildCameraRows = false;
		m_bRebuildLightRows = false;
		m_bRebuildMeshRows = false;
		m_bSkyChanged = false;
	}

	WorldReadView GameWorldState::AcquireReadView(std::uint64_t generation) const noexcept
	{
		return WorldReadView(m_publishedReadView.load(std::memory_order_acquire), generation);
	}
}
