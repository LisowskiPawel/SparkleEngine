#pragma once

#include "GameFramework/Public/World/WorldReadView.h"
#include "World/ECS/ComponentStorage.h"

#include <optional>

struct WorldReadView::Storage final
{
	ECS::ComponentStorage<WorldCameraReadData> Cameras;
	ECS::ComponentStorage<WorldLightReadData> Lights;
	ECS::ComponentStorage<WorldMeshReadData> Meshes;
	EntityId::Slot ActiveCamera = 0;
	std::optional<SceneSkyDesc> Sky;
};
