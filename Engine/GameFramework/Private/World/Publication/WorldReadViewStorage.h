#pragma once

#include "GameFramework/Public/World/WorldReadView.h"

#include <optional>
#include <vector>

struct WorldReadView::Storage final
{
	WorldSequence Sequence = 0;
	std::shared_ptr<const std::vector<WorldCameraReadData>> Cameras;
	std::shared_ptr<const std::vector<WorldLightReadData>> Lights;
	std::shared_ptr<const std::vector<WorldMeshReadData>> Meshes;
	std::optional<SkyEnvironment> Sky;
};
