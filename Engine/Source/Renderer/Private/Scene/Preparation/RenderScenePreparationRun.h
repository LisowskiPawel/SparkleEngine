#pragma once

#include "Scene/Preparation/RenderJointMatrixPreparation.h"
#include "Scene/Preparation/RenderLightPreparation.h"

#include <vector>

struct RenderScenePreparationRun final
{
	std::vector<PreparedRenderLight> PreparedLights;
	std::vector<RenderJointMatrixCopyRange> JointMatrixCopyRanges;
};
