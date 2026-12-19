#include "World/GameWorldState.h"

#include "Core/Public/Math/WorldCoordinateSystem.h"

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
		const auto& camera = *m_registry.Get<Camera>(entity);
		const Transform transform = ReadTransform(entity);
		const auto rotation = transform.GetRotationEuler();
		const auto quaternion = DirectX::XMLoadFloat4(&m_registry.Get<LocalTransform>(entity)->Rotation);
		const auto forward = DirectX::XMVectorSet(WorldCoordinates::kForwardX, WorldCoordinates::kForwardY, WorldCoordinates::kForwardZ, 0.0f);
		const auto direction = DirectX::XMVector3Normalize(DirectX::XMVector3Rotate(forward, quaternion));

		WorldCameraReadData read{
		    .Entity = entity,
		    .Name = m_registry.Get<Name>(entity)->Value,
		    .Description =
		        {.position = transform.GetTranslation(),
		            .yawRadians = rotation.y,
		            .pitchRadians = rotation.x,
		            .fovYDegrees = camera.FovYDegrees,
		            .nearZ = camera.NearZ,
		            .farZ = camera.FarZ,
		            .projectionKind = camera.ProjectionKind},
		    .LocalTransform = transform,
		    .AspectRatio = camera.AspectRatio,
		    .bVisible = ReadVisibility(entity),
		    .bActive = entity == m_activeCamera};
		DirectX::XMStoreFloat3(&read.Direction, direction);
		return read;
	}

	WorldLightReadData GameWorldState::BuildLightReadData(EntityId entity) const
	{
		const auto& light = *m_registry.Get<Light>(entity);
		return {
		    .Entity = entity,
		    .Description = {
		        .common = {.name = m_registry.Get<Name>(entity)->Value, .worldTransform = m_registry.Get<WorldTransform>(entity)->Matrix, .color = light.Color, .bVisible = ReadVisibility(entity)},
		        .payload = light.Payload}};
	}

	WorldMeshReadData GameWorldState::BuildMeshReadData(EntityId entity) const
	{
		const auto& mesh = *m_registry.Get<MeshInstance>(entity);
		return {.Entity = entity, .LocalTransform = ReadTransform(entity), .Material = mesh.Material, .MeshAssetId = mesh.MeshAssetId, .Kind = mesh.Kind, .bVisible = ReadVisibility(entity)};
	}

	void GameWorldState::PublishReadView(std::span<const EntityId> changes)
	{
		const auto previous = m_publishedReadView.load(std::memory_order_acquire);
		const WorldReadView::Storage empty;
		const auto& baseline = previous ? *previous : empty;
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
}
