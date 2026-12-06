#pragma once

#include <span>
#include <vector>

struct ImportedCamera;

namespace Assets
{
	struct CookedSceneCameraRecord;
}

namespace CookedSceneCameraBuilder
{
	void BuildCameras(std::span<const ImportedCamera> cameras, std::vector<Assets::CookedSceneCameraRecord>& records);
}
