#pragma once

#include "World/Extraction/WorldExtractionStorage.h"

#include <cstdint>
#include <span>

struct LevelResources;

namespace ECS
{
	class EntityRegistry;
	struct MeshInstance;

	class MeshExtractionSystemExecution final
	{
	public:
		MeshExtractionSystemExecution(const EntityRegistry& registry, const LevelResources& resources, std::uint32_t sceneIdentity, std::span<WorldExtractionStorage::MeshSlot> slots);

		std::uint32_t GetMeshCount() const noexcept;
		bool Run(std::uint32_t begin, std::uint32_t end);

	private:
		void ExtractMesh(EntityId entity, const MeshInstance& mesh, WorldExtractionStorage::MeshSlot& slot) const;

		const EntityRegistry& m_registry;
		const LevelResources& m_resources;
		std::uint32_t m_sceneIdentity;
		std::span<WorldExtractionStorage::MeshSlot> m_slots;
	};
}
