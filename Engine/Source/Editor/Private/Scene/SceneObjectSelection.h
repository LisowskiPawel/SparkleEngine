// Identifies which scene object the user has selected.

#pragma once

#include "GameFramework/Public/World/EntityId.h"

#include <cstdint>

enum class SceneObjectType : std::uint8_t
{
	None = 0,
	Camera,
	Sky,
	Light,
	Mesh
};

struct SceneObjectSelection final
{
	SceneObjectType Type = SceneObjectType::None;
	EntityId Entity;

	bool operator==(const SceneObjectSelection&) const noexcept = default;
};
