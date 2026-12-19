#pragma once

#include "Assets/Public/Scene/Camera/SceneCameraEntry.h"
#include "Assets/Public/Cooked/CookedSceneCameraRecord.h"

namespace Assets
{
	SceneCameraEntry BuildSceneAssetCamera(const CookedSceneCameraRecord& cameraRecord);
}
