#pragma once

#include "Assets/Public/Cooked/CookedSceneLightRecord.h"
#include "Assets/Public/Scene/Lighting/SceneLightDesc.h"

namespace Assets
{
	SceneLightDesc BuildSceneAssetLight(const CookedSceneLightRecord& lightRecord);
}
