#include "World/GameWorldState.h"

#include "World/ECS/Components/EditorComponents.h"
#include "World/ECS/Components/RenderingComponents.h"
#include "World/ECS/Components/TransformComponents.h"
#include "World/WorldTransformConversion.h"

namespace ECS
{
	void GameWorldState::AddLight(SceneLightDesc&& desc)
	{
		const EntityId entity = m_registry.Create();
		const Transform transform(DirectX::XMLoadFloat4x4(&desc.common.worldTransform));
		const LocalTransform local = WorldTransformConversion::ToLocal(transform);
		Light light{.Color = desc.common.color, .Payload = std::move(desc.payload)};

		m_registry.Add(entity, local);
		m_registry.Add(entity, WorldTransform{});
		m_registry.Add(entity, std::move(light));
		m_registry.Add(entity, Visibility{.bVisible = desc.common.bVisible});
		m_registry.Add(entity, Name{std::move(desc.common.name)});
	}

	void GameWorldState::WriteLight(EntityId entity, SceneLightDesc&& desc)
	{
		const Transform transform(DirectX::XMLoadFloat4x4(&desc.common.worldTransform));
		*m_registry.GetMutable<Light>(entity) = Light{.Color = desc.common.color, .Payload = std::move(desc.payload)};
		m_registry.GetMutable<Name>(entity)->Value = std::move(desc.common.name);
		m_registry.GetMutable<Visibility>(entity)->bVisible = desc.common.bVisible;
		WriteTransform(entity, transform);
	}
}
