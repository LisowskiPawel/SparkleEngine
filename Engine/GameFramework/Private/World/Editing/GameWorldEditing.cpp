#include "World/GameWorld.h"

#include "Assets/Public/Level/LevelDocument.h"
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
		if (command.Value && !LevelParsing::CanUseSkyTexture(command.Value->skyTexture.texturePath))
		{
			return false;
		}
		WriteSkyEnvironment(std::move(command.Value));
		return true;
	}

	bool GameWorldState::ApplyCommand(SetMaterialVariantCommand command)
	{
		return m_resources.MaterialVariants.Select(command.Value, *this);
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
