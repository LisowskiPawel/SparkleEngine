// Ties the exposure downsample shaders to their shader sources.

#include "Passes/PostProcessing/Exposure/ExposureDownsampleShaders.h"

#include "RHI/Public/Shaders/GlobalShader.h"

IMPLEMENT_GLOBAL_SHADER(ExposureDownsampleSceneCS, "/Engine/Passes/PostProcessing/Exposure/ExposureDownsample.hlsl", "DownsampleScene", Compute);
IMPLEMENT_GLOBAL_SHADER(ExposureDownsampleTextureCS, "/Engine/Passes/PostProcessing/Exposure/ExposureDownsample.hlsl", "DownsampleMoments", Compute);
