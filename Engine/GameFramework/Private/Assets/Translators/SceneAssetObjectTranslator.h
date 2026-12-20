#pragma once

#include "Assets/Public/Scene/Camera/SceneCameraEntry.h"
#include "Assets/Public/Scene/Lighting/SceneLightDesc.h"

namespace Assets
{
	struct CookedSceneCameraRecord;
	struct CookedSceneLightRecord;

	SceneCameraEntry BuildSceneAssetCamera(const CookedSceneCameraRecord& camera);
	SceneLightDesc BuildSceneAssetLight(const CookedSceneLightRecord& light);
}
