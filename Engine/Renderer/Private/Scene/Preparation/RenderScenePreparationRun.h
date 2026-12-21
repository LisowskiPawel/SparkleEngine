#pragma once

#include "Scene/Preparation/Deformation/RenderDeformationPreparation.h"
#include "Scene/Preparation/Lighting/RenderLightPreparation.h"

#include <vector>

struct RenderScenePreparationRun final
{
	std::vector<PreparedRenderLight> PreparedLights;
	std::vector<RenderJointMatrixCopyRange> JointMatrixCopyRanges;
};
