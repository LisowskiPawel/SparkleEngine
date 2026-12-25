// Ties the exposure adaptation shader to its shader source.

#include "Passes/PostProcessing/Exposure/ExposureAdaptationShader.h"

#include "RHI/Public/Shaders/GlobalShader.h"

IMPLEMENT_GLOBAL_SHADER(ExposureAdaptationCS, "/Engine/Passes/PostProcessing/Exposure/ExposureAdaptation.hlsl", "main", Compute);
