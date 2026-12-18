#pragma once

#include "GameFramework/Public/World/EntityId.h"

#include <cstdint>
#include <span>

namespace ECS
{
	class EntityRegistry;

	class TransformSystemExecution final
	{
	public:
		TransformSystemExecution(EntityRegistry& registry, std::span<const EntityId> dirtyTransforms);

		std::uint32_t GetDirtyTransformCount() const noexcept;
		bool RunTransforms(std::uint32_t begin, std::uint32_t end);

	private:
		EntityRegistry& m_registry;
		std::span<const EntityId> m_dirtyTransforms;
	};
}
