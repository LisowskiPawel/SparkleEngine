#include "PCH.h"
#include "World/GameWorldState.h"

#include "World/ECS/Components/EditorComponents.h"
#include "World/ECS/Components/RenderingComponents.h"
#include "World/ECS/Components/TransformComponents.h"
#include "World/WorldTransformConversion.h"

namespace ECS
{
	EntityId GameWorldState::AddLight(SceneLightDesc&& desc)
	{
		const EntityId entity = m_registry.Create();
		if (!entity.IsValid())
		{
			return entity;
		}
		const Transform transform(DirectX::XMLoadFloat4x4(&desc.common.worldTransform));
		const LocalTransform local = WorldTransformConversion::ToLocal(transform);
		Light light{.Color = desc.common.color, .Payload = std::move(desc.payload)};

		const bool bLocalAdded = m_registry.Add(entity, local);
		const bool bTransformsAdded = bLocalAdded && m_registry.Add(entity, WorldTransform{});
		const bool bLightAdded = bTransformsAdded && m_registry.Add(entity, std::move(light));
		const bool bVisibilityAdded = bLightAdded && (m_registry.Add(entity, Visibility{.bVisible = desc.common.bVisible}));
		const bool bNameAdded = bVisibilityAdded && (m_registry.Add(entity, Name{std::move(desc.common.name)}));

		if (!bNameAdded)
		{
			m_registry.Destroy(entity);
			return EntityId::Invalid();
		}
		MarkTransformDirty(entity);
		RecordChange(entity);
		return entity;
	}

	std::optional<SceneLightDesc> GameWorldState::ReadLight(EntityId entity) const
	{
		const Light* light = m_registry.Get<Light>(entity);
		if (light == nullptr)
		{
			return std::nullopt;
		}
		SceneLightDesc desc;
		if (const Name* name = m_registry.Get<Name>(entity))
		{
			desc.common.name = name->Value;
		}
		if (const WorldTransform* transform = m_registry.Get<WorldTransform>(entity))
		{
			desc.common.worldTransform = transform->Matrix;
		}
		desc.common.color = light->Color;
		desc.common.bVisible = ReadVisibility(entity);
		desc.payload = light->Payload;
		return desc;
	}

	bool GameWorldState::WriteLight(EntityId entity, SceneLightDesc&& desc)
	{
		if (m_registry.Get<Light>(entity) == nullptr)
		{
			return false;
		}
		const Transform transform(DirectX::XMLoadFloat4x4(&desc.common.worldTransform));
		if (!WriteTransform(entity, transform))
		{
			return false;
		}
		Light light{.Color = desc.common.color, .Payload = std::move(desc.payload)};

		const bool bLightWritten = m_registry.Replace(entity, std::move(light));
		const bool bNameWritten = bLightWritten && (m_registry.Replace(entity, Name{std::move(desc.common.name)}));
		const bool bWritten = bNameWritten && (WriteVisibility(entity, desc.common.bVisible));

		if (bWritten)
		{
			RecordChange(entity);
		}
		return bWritten;
	}

}
