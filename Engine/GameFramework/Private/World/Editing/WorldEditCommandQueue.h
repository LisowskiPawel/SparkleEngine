#pragma once

#include "GameFramework/Public/World/WorldEditCommand.h"

#include <cstddef>
#include <vector>

namespace ECS
{
	class GameWorldState;
}
class MaterialVariantResourceStore;

// Owns bounded admission, target validation, and world-boundary application of semantic edits.
// GameWorld only establishes the boundary at which this capability runs.
class WorldEditCommandQueue final
{
public:
	bool IsEmpty() const noexcept { return m_pendingEdits.empty(); }

	WorldEditResult Submit(WorldEditPayload payload, const ECS::GameWorldState& state, const MaterialVariantResourceStore& variants);
	void Apply(ECS::GameWorldState& state, MaterialVariantResourceStore& variants);
	void Clear() noexcept;

private:
	static bool IsTargetAvailable(const WorldEditPayload& payload, const ECS::GameWorldState& state, const MaterialVariantResourceStore& variants);
	static void ApplyPayload(WorldEditPayload& payload, ECS::GameWorldState& state, MaterialVariantResourceStore& variants);

	static constexpr std::size_t MaximumPendingEditCount = 4096;
	std::vector<WorldEditPayload> m_pendingEdits;
};
