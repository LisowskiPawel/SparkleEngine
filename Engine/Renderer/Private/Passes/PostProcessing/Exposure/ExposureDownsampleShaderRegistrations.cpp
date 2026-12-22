#include "PCH.h"

#include "Passes/PostProcessing/Exposure/ExposureDownsampleShaders.h"

IMPLEMENT_GLOBAL_SHADER(ExposureDownsampleSceneCS, "/Engine/Passes/PostProcessing/Exposure/ExposureDownsample.hlsl", "DownsampleScene", Compute);
IMPLEMENT_GLOBAL_SHADER(ExposureDownsampleTextureCS, "/Engine/Passes/PostProcessing/Exposure/ExposureDownsample.hlsl", "DownsampleMoments", Compute);
