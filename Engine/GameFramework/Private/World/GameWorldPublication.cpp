#include "PCH.h"
#include "World/GameWorldState.h"

#include "World/ECS/Components/EditorComponents.h"
#include "World/ECS/Components/RenderingComponents.h"
#include "World/ECS/Components/TransformComponents.h"
#include "World/Publication/WorldReadViewStorage.h"

#include <algorithm>
#include <utility>

template <typename Row, typename Component> static std::shared_ptr<const std::vector<Row>> PublishRows(
    const ECS::ComponentStorage<Component>& components,
    const std::shared_ptr<const std::vector<Row>>& previous,
    std::span<const EntityId> changes,
    const ECS::GameWorldState& world,
    Row (ECS::GameWorldState::*read)(EntityId) const)
{
	if (!previous)
	{
		const auto entities = components.GetEntities();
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
		const auto& rows = edited ? *edited : *previous;
		const auto position = std::ranges::lower_bound(rows, entity, {}, &Row::Entity);
		const bool bWasPresent = position != rows.end() && position->Entity == entity;
		const bool bIsPresent = components.Get(entity) != nullptr;
		if (!bWasPresent && !bIsPresent)
		{
			continue;
		}

		const auto index = position - rows.begin();
		if (!edited)
		{
			edited = std::make_shared<std::vector<Row>>(*previous);
		}
		const auto destination = edited->begin() + index;
		if (!bIsPresent)
		{
			edited->erase(destination);
		}
		else if (bWasPresent)
		{
			*destination = (world.*read)(entity);
		}
		else
		{
			edited->insert(destination, (world.*read)(entity));
		}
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

	void GameWorldState::PublishReadView(std::span<const EntityId> changes, bool bFullBaseline)
	{
		const auto previous = m_publishedReadView.load(std::memory_order_acquire);
		const WorldReadView::Storage empty;
		const auto& baseline = previous && !bFullBaseline ? *previous : empty;
		auto next = std::make_shared<WorldReadView::Storage>();
		next->Sequence = previous ? previous->Sequence + 1 : 1;
		next->Cameras = PublishRows(m_registry.GetStorage<Camera>(), baseline.Cameras, changes, *this, &GameWorldState::BuildCameraReadData);
		next->Lights = PublishRows(m_registry.GetStorage<Light>(), baseline.Lights, changes, *this, &GameWorldState::BuildLightReadData);
		next->Meshes = PublishRows(m_registry.GetStorage<MeshInstance>(), baseline.Meshes, changes, *this, &GameWorldState::BuildMeshReadData);
		next->Sky = m_skyEnvironment;
		m_publishedReadView.store(std::move(next), std::memory_order_release);
	}

	void GameWorldState::CommitExtraction()
	{
		m_extraction.CommitMeshes(m_meshInstanceGroups);
		PublishPendingChanges();
	}
}
