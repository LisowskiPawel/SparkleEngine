// Averages the frames of an unchanged image, whose noise therefore falls with every frame until only the ground truth is left.

#pragma once

#include "Passes/Lighting/LitSceneColor.h"

class FrameGraph;
struct RenderFrame;

LitSceneColor AddLinearDenoisingPass(FrameGraph& graph, const RenderFrame& frame, const LitSceneColor& noisyColor);
