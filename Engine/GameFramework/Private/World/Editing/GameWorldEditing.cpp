#include "World/GameWorld.h"

#include "Assets/Public/Cooked/CookedAssetPaths.h"
#include "World/GameWorldState.h"

#include <algorithm>
#include <ranges>
#include <utility>

namespace ECS
{
	bool GameWorldState::ApplyEdit(WorldEditPayload payload)
	{
		return std::visit([this](auto&& command) { return ApplyCommand(std::move(command)); }, std::move(payload));
	}

	bool GameWorldState::ApplyCommand(SetSkyEnvironmentCommand&& command)
	{
		const bool bHasReference = command.Value && !command.Value->texturePath.empty();
		if (bHasReference && !Filesystem::ResolveCookedTexturePath(command.Value->texturePath))
		{
			return false;
		}
		if (m_scene->Sky != command.Value)
		{
			EditScene().Sky = std::move(command.Value);
		}
		return true;
	}

	bool GameWorldState::ApplyCommand(SetMaterialVariantCommand command)
	{
		const auto index = command.Value;
		if (index == m_scene->ActiveMaterialVariant)
		{
			return true;
		}
		if (index != kInvalidMaterialVariantIndex && (!m_scene->MaterialVariantNames || index >= m_scene->MaterialVariantNames->size()))
		{
			return false;
		}

		using Assets::CookedSceneMaterialVariantMappingRecord;
		for (const auto& mesh : m_variantMeshes)
		{
			const auto& binding = m_meshBindings[mesh.Slot];
			const auto mappings = std::ranges::equal_range(m_variantMappings, binding.MeshResourceIndex, {}, &CookedSceneMaterialVariantMappingRecord::meshAssetIndex);
			const auto reverseMappings = std::views::reverse(mappings);
			const auto match = std::ranges::find(reverseMappings, index, &CookedSceneMaterialVariantMappingRecord::variantIndex);
			MaterialHandle material = mesh.BaseMaterial;
			if (match != reverseMappings.end())
			{
				material = MaterialHandle(match->materialAssetIndex, material.GetGeneration());
			}
			if (m_scene->Meshes.GetComponents()[mesh.Slot].Material != material)
			{
				EditScene().Meshes.EditAt(mesh.Slot).Material = material;
			}
		}
		EditScene().ActiveMaterialVariant = index;
		return true;
	}
}

WorldEditResult GameWorld::SubmitEdit(WorldEditPayload payload, std::uint64_t expectedGeneration)
{
	if (expectedGeneration != m_generation)
	{
		return {.Status = WorldEditResultStatus::Stale, .Message = "The editor selection belongs to an older level."};
	}
	if (!HasPublishedLevel())
	{
		return {.Message = "No level is available for editing."};
	}
	if (!m_state->ApplyEdit(std::move(payload)))
	{
		return {.Message = "The semantic edit target or value is unavailable."};
	}
	return {.Status = WorldEditResultStatus::Accepted};
}
