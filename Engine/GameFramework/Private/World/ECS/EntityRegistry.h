#pragma once

#include "GameFramework/Public/World/EntityId.h"
#include "World/ECS/WorldComponentStores.h"

#include <span>
#include <utility>

namespace ECS
{
	class CameraMovementSystem;

	class EntityRegistry final
	{
	public:
		EntityId Create();
		bool IsAlive(EntityId entity) const noexcept;

		template <ComponentStorageCompatible T> void Add(EntityId entity, T component) { std::get<ComponentStorage<T>>(m_components).Add(entity, std::move(component)); }

		template <ComponentStorageCompatible T> bool Replace(EntityId entity, T component)
		{
			ComponentStorage<T>& storage = std::get<ComponentStorage<T>>(m_components);
			return storage.Replace(entity, std::move(component));
		}

		template <ComponentStorageCompatible T> const T* Get(EntityId entity) const noexcept { return GetStorage<T>().Get(entity); }

		template <ComponentStorageCompatible T> const ComponentStorage<T>& GetStorage() const noexcept { return std::get<ComponentStorage<T>>(m_components); }

	private:
		friend class CameraMovementSystem;
		friend class GameWorldState;

		template <ComponentStorageCompatible T> T* GetMutable(EntityId entity) noexcept { return std::get<ComponentStorage<T>>(m_components).GetMutable(entity); }

		EntityId::Slot m_entityCount = 0;
		WorldComponentStores m_components;
	};
}
