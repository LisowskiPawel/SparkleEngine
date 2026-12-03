#include "PCH.h"
#include "World/GameWorldState.h"

#include "World/ECS/Components/EditorComponents.h"
#include "World/ECS/Components/RenderingComponents.h"
#include "World/ECS/Components/TransformComponents.h"
#include "World/Publication/WorldReadViewStorage.h"

#include <algorithm>
#include <utility>

template <typename Row> static std::shared_ptr<const std::vector<Row>> PublishRows(
    std::span<const EntityId> entities,
    const std::shared_ptr<const std::vector<Row>>& previous,
    std::span<const EntityId> changes,
    const ECS::GameWorldState& world,
    Row (ECS::GameWorldState::*read)(EntityId) const)
{
	if (!previous)
	{
		if (entities.empty())
		{
			return {};
		}
		auto rows = std::make_shared<std::vector<Row>>();
		rows->reserve(entities.size());
		for (EntityId entity : entities)
		{
			rows->push_back((world.*read)(entity));
		}
		std::ranges::sort(*rows, {}, &Row::Entity);
		return rows;
	}

	std::shared_ptr<std::vector<Row>> edited;
	for (EntityId entity : changes)
	{
		const auto position = std::ranges::lower_bound(*previous, entity, {}, &Row::Entity);
		if (position == previous->end() || position->Entity != entity)
		{
			continue;
		}

		if (!edited)
		{
			edited = std::make_shared<std::vector<Row>>(*previous);
		}
		(*edited)[position - previous->begin()] = (world.*read)(entity);
	}
	return edited ? std::move(edited) : previous;
}

namespace ECS
{
	WorldReadView GameWorldState::AcquireEmptyReadView(std::uint64_t generation) noexcept
	{
		static const WorldReadView::Storage empty;
		return WorldReadView(std::shared_ptr<const WorldReadView::Storage>(std::shared_ptr<const WorldReadView::Storage>{}, &empty), generation);
	}

	const MeshSourceIdentity& GameWorldState::GetMeshSourceIdentity(EntityId entity) const noexcept
	{
		return *m_registry.Get<MeshSourceIdentity>(entity);
	}

	WorldCameraReadData GameWorldState::BuildCameraReadData(EntityId entity) const
	{
		WorldCameraReadData read;
		read.Entity = entity;
		if (const std::optional<SceneCameraEntry> entry = ReadCamera(entity))
		{
			read.Name = entry->name;
			read.Description = entry->desc;
		}
		read.LocalTransform = ReadTransform(entity);
		if (const CameraDerivedState* derived = m_registry.Get<CameraDerivedState>(entity))
		{
			read.Direction = derived->Direction;
		}
		if (const Camera* camera = m_registry.Get<Camera>(entity))
		{
			read.AspectRatio = camera->AspectRatio;
			read.bActive = camera->bActive;
		}
		read.bVisible = ReadVisibility(entity);
		return read;
	}

	WorldLightReadData GameWorldState::BuildLightReadData(EntityId entity) const
	{
		WorldLightReadData read;
		read.Entity = entity;
		if (std::optional<SceneLightDesc> light = ReadLight(entity))
		{
			read.Description = std::move(*light);
		}
		return read;
	}

	WorldMeshReadData GameWorldState::BuildMeshReadData(EntityId entity) const
	{
		WorldMeshReadData read;
		read.Entity = entity;
		read.LocalTransform = ReadTransform(entity);
		if (const MeshInstance* mesh = m_registry.Get<MeshInstance>(entity))
		{
			read.Material = mesh->Material;
			read.MeshAssetId = mesh->MeshAssetId;
			read.Kind = mesh->Kind;
		}
		read.bVisible = ReadVisibility(entity);
		return read;
	}

	void GameWorldState::PublishReadView(std::span<const EntityId> changes)
	{
		const auto previous = m_publishedReadView.load(std::memory_order_acquire);
		const WorldReadView::Storage empty;
		const auto& baseline = previous && !m_bForceFullPublication ? *previous : empty;
		const auto& cameras = m_bRebuildCameraRows ? empty.Cameras : baseline.Cameras;
		const auto& lights = m_bRebuildLightRows ? empty.Lights : baseline.Lights;
		const auto& meshes = m_bRebuildMeshRows ? empty.Meshes : baseline.Meshes;
		auto next = std::make_shared<WorldReadView::Storage>();
		next->Cameras = PublishRows(m_registry.GetStorage<Camera>().GetEntities(), cameras, changes, *this, &GameWorldState::BuildCameraReadData);
		next->Lights = PublishRows(m_registry.GetStorage<Light>().GetEntities(), lights, changes, *this, &GameWorldState::BuildLightReadData);
		next->Meshes = PublishRows(m_registry.GetStorage<MeshInstance>().GetEntities(), meshes, changes, *this, &GameWorldState::BuildMeshReadData);
		next->Sky = m_skyEnvironment;
		m_publishedReadView.store(std::move(next), std::memory_order_release);
	}

	void GameWorldState::CommitExtraction()
	{
		m_extraction.CommitMeshes(m_meshInstanceGroups);
		PublishPendingChanges();
	}
}
