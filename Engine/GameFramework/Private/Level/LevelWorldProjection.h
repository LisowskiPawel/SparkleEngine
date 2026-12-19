#pragma once

#include "Assets/Public/Level/LevelDesc.h"

class WorldReadView;
struct LevelResources;

namespace ECS
{
	class GameWorldState;
}

LevelDesc CaptureLevelWorldState(const LevelDesc& document, const WorldReadView& view, const ECS::GameWorldState& state, const LevelResources& resources);
