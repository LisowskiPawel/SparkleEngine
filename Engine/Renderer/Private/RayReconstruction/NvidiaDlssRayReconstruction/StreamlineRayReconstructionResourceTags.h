#pragma once

#include "RayReconstruction/RayReconstructionProvider.h"

#include <sl.h>

sl::Result TagRayReconstructionResourcesForFrame(const sl::FrameToken& frameToken, sl::ViewportHandle viewport, const RayReconstructionEvaluationDesc& evaluation) noexcept;
