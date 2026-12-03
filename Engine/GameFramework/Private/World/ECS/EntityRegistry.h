#pragma once

#include "GameFramework/Public/World/EntityId.h"
#include "World/ECS/WorldComponentStores.h"

#include <cstdint>
#include <cstddef>
#include <utility>
#include <vector>

namespace ECS
{
	class AnimationSystemExecution;
	class CameraMovementSystem;
	class EntityIterationScope;
	class TransformSystemExecution;

	class EntityRegistry final
	{
	public:
		EntityRegistry() = default;
		EntityRegistry(const EntityRegistry&) = delete;
		EntityRegistry& operator=(const EntityRegistry&) = delete;
		EntityRegistry(EntityRegistry&&) = delete;
		EntityRegistry& operator=(EntityRegistry&&) = delete;

		EntityId Create();
		bool Destroy(EntityId entity);
		bool IsAlive(EntityId entity) const noexcept;

		bool IsStructureFrozen() const noexcept { return m_bStructureFrozen; }

		template <ComponentStorageCompatible T> bool Add(EntityId entity, T component)
		{
			if (!CanMutateStructure() || !IsAlive(entity))
			{
				return false;
			}

			ComponentStorage<T>& storage = std::get<ComponentStorage<T>>(m_components);
			return storage.Add(entity, std::move(component));
		}

		template <ComponentStorageCompatible T> bool Replace(EntityId entity, T component)
		{
			const bool bCanReplace = CanMutateStructure() && IsAlive(entity);
			if (!bCanReplace)
			{
				return false;
			}

			ComponentStorage<T>& storage = std::get<ComponentStorage<T>>(m_components);
			return storage.Replace(entity, std::move(component));
		}

		template <ComponentStorageCompatible T> const T* Get(EntityId entity) const noexcept { return IsAlive(entity) ? GetStorage<T>().Get(entity) : nullptr; }

		template <ComponentStorageCompatible T> const ComponentStorage<T>& GetStorage() const noexcept { return std::get<ComponentStorage<T>>(m_components); }
		std::span<AnimationState> EditAnimationStates() noexcept { return std::get<ComponentStorage<AnimationState>>(m_components).EditComponents(); }

	private:
		friend class CameraMovementSystem;
		friend class EntityIterationScope;
		friend class TransformSystemExecution;

		struct EntitySlot final
		{
			EntityId::Generation Generation = 1;
			bool bAlive = false;
		};

		bool CanMutateStructure() const noexcept { return !m_bStructureFrozen; }

		template <ComponentStorageCompatible T> T* GetMutable(EntityId entity) noexcept { return IsAlive(entity) ? std::get<ComponentStorage<T>>(m_components).GetMutable(entity) : nullptr; }

		std::vector<EntitySlot> m_slots;
		std::vector<EntityId::Slot> m_freeSlots;
		WorldComponentStores m_components;
		bool m_bStructureFrozen = false;
	};
}
