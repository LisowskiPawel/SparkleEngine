#pragma once

#include "GameFramework/Public/Rendering/RenderSceneDynamicData.h"

#include <cstdint>
#include <span>

namespace ECS
{
	class EntityRegistry;

	class MeshExtractionSystemExecution final
	{
	public:
		MeshExtractionSystemExecution(const EntityRegistry& registry, std::uint32_t sceneIdentity, std::span<RenderObjectDynamicData> slots);

		std::uint32_t GetMeshCount() const noexcept;
		bool Run(std::uint32_t begin, std::uint32_t end);

	private:
		const EntityRegistry& m_registry;
		std::uint32_t m_sceneIdentity;
		std::span<RenderObjectDynamicData> m_slots;
	};
}
