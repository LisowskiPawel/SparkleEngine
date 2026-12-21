#include "World/GameWorld.h"

#include "Assets/Public/Cooked/CookedAssetPaths.h"
#include "World/GameWorldState.h"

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
		WriteSkyEnvironment(std::move(command.Value));
		return true;
	}

	bool GameWorldState::ApplyCommand(SetMaterialVariantCommand command)
	{
		const auto index = command.Value;
		if (index == m_activeMaterialVariant)
		{
			return true;
		}
		if (index != kInvalidMaterialVariantIndex && (!m_materialVariantNames || index >= m_materialVariantNames->size()))
		{
			return false;
		}

		for (const auto& binding : m_variantBindings)
		{
			if (binding.Variant == m_activeMaterialVariant)
			{
				m_meshes.Edit(binding.Entity)->Material = binding.BaseMaterial;
			}
		}
		for (const auto& binding : m_variantBindings)
		{
			if (binding.Variant == index)
			{
				m_meshes.Edit(binding.Entity)->Material = binding.Material;
			}
		}
		m_activeMaterialVariant = index;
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
