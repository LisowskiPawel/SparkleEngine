#include "GameFramework/Public/World/GameWorld.h"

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
		if (m_scene->Sky != command.Value)
		{
			EditScene().Sky = std::move(command.Value);
		}
		return true;
	}
}

WorldEditResult GameWorld::SubmitEdit(WorldEditPayload payload, std::uint64_t expectedGeneration)
{
	if (expectedGeneration != m_generation)
	{
		return {.Status = WorldEditResultStatus::Stale, .Message = "The editor selection belongs to an older level."};
	}
	if (!m_state)
	{
		return {.Message = "No level is available for editing."};
	}
	if (!m_state->ApplyEdit(std::move(payload)))
	{
		return {.Message = "The semantic edit target or value is unavailable."};
	}
	return {.Status = WorldEditResultStatus::Accepted};
}
