#pragma once

#include "GameFramework/Public/World/WorldReadView.h"
#include "World/ECS/ComponentStorage.h"

#include <optional>
#include <vector>

struct WorldReadView::Storage final
{
	ECS::ComponentStorage<WorldCameraReadData> Cameras;
	ECS::ComponentStorage<WorldLightReadData> Lights;
	ECS::ComponentStorage<WorldMeshReadData> Meshes;
	EntityId::Slot ActiveCamera = EntityId::InvalidSlot;
	std::optional<SceneSkyDesc> Sky;
	std::shared_ptr<const std::vector<std::string>> MaterialVariantNames;
	MaterialVariantIndex ActiveMaterialVariant = kInvalidMaterialVariantIndex;
};
