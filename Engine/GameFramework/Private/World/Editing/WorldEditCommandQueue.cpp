#include "PCH.h"

#include "WorldEditCommandQueue.h"

#include "Level/Parsing/SkySectionParser.h"
#include "World/GameWorldState.h"
#include "World/Resources/MaterialVariantResourceStore.h"

#include <type_traits>
#include <utility>

WorldEditResult WorldEditCommandQueue::Submit(WorldEditPayload payload, const ECS::GameWorldState& state, const MaterialVariantResourceStore& variants)
{
	if (m_pendingEdits.size() >= MaximumPendingEditCount)
	{
		return {.Message = "The bounded world-edit queue is full."};
	}
	if (!IsTargetAvailable(payload, state, variants))
	{
		return {.Message = "The semantic edit target or value is unavailable."};
	}

	m_pendingEdits.push_back(std::move(payload));
	return {.Status = WorldEditResultStatus::Accepted};
}

void WorldEditCommandQueue::Apply(ECS::GameWorldState& state, MaterialVariantResourceStore& variants)
{
	for (WorldEditPayload& pending : m_pendingEdits)
	{
		ApplyPayload(pending, state, variants);
	}
	Clear();
}

void WorldEditCommandQueue::Clear() noexcept
{
	m_pendingEdits.clear();
}

bool WorldEditCommandQueue::IsTargetAvailable(const WorldEditPayload& payload, const ECS::GameWorldState& state, const MaterialVariantResourceStore& variants)
{
	const auto isTargetAvailable = [&state, &variants](const auto& command)
	{
		using T = std::decay_t<decltype(command)>;
		if constexpr (std::is_same_v<T, SetActiveCameraCommand> || std::is_same_v<T, SetCameraDescriptionCommand>)
		{
			return state.IsCamera(command.Entity);
		}
		else if constexpr (std::is_same_v<T, SetLocalTransformCommand> || std::is_same_v<T, SetEntityVisibilityCommand>)
		{
			return state.IsAlive(command.Entity);
		}
		else if constexpr (std::is_same_v<T, SetLightDescriptionCommand>)
		{
			return state.ReadLight(command.Entity).has_value();
		}
		else if constexpr (std::is_same_v<T, SetMaterialVariantCommand>)
		{
			return variants.CanSelect(command.Value);
		}
		else if constexpr (std::is_same_v<T, SetSkyEnvironmentCommand>)
		{
			return !command.Value || LevelParsing::CanUseSkyTexture(command.Value->skyTexture.texturePath);
		}
	};

	return std::visit(isTargetAvailable, payload);
}

void WorldEditCommandQueue::ApplyPayload(WorldEditPayload& payload, ECS::GameWorldState& state, MaterialVariantResourceStore& variants)
{
	const auto applyCommand = [&state, &variants](auto& command)
	{
		using T = std::decay_t<decltype(command)>;
		if constexpr (std::is_same_v<T, SetActiveCameraCommand>)
		{
			(void) state.SetActiveCamera(command.Entity);
		}
		else if constexpr (std::is_same_v<T, SetLocalTransformCommand>)
		{
			(void) state.WriteTransform(command.Entity, command.Value);
		}
		else if constexpr (std::is_same_v<T, SetCameraDescriptionCommand>)
		{
			(void) state.WriteCameraDesc(command.Entity, command.Value);
		}
		else if constexpr (std::is_same_v<T, SetEntityVisibilityCommand>)
		{
			(void) state.WriteVisibility(command.Entity, command.bValue);
		}
		else if constexpr (std::is_same_v<T, SetLightDescriptionCommand>)
		{
			(void) state.WriteLight(command.Entity, std::move(command.Value));
		}
		else if constexpr (std::is_same_v<T, SetSkyEnvironmentCommand>)
		{
			if (command.Value)
			{
				state.WriteSkyEnvironment(std::move(*command.Value));
			}
			else
			{
				state.RemoveSkyEnvironment();
			}
		}
		else if constexpr (std::is_same_v<T, SetMaterialVariantCommand>)
		{
			variants.Select(command.Value, state);
		}
	};

	std::visit(applyCommand, payload);
}
