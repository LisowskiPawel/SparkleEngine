#pragma once

#include "GameFramework/Public/World/WorldReadView.h"

#include <optional>
#include <vector>

struct WorldReadView::Storage final
{
	std::shared_ptr<const std::vector<WorldCameraReadData>> Cameras;
	std::shared_ptr<const std::vector<WorldLightReadData>> Lights;
	std::shared_ptr<const std::vector<WorldMeshReadData>> Meshes;
	EntityId ActiveCamera;
	std::optional<SkyEnvironment> Sky;
	std::shared_ptr<const std::vector<std::string>> MaterialVariantNames;
	MaterialVariantIndex ActiveMaterialVariant = kInvalidMaterialVariantIndex;
};
