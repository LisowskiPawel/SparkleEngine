// Ties the direct shadow signal shader to its shader source.

#include "Passes/Lighting/Shadows/DirectShadowSignalShader.h"

#include "RHI/Public/Shaders/GlobalShader.h"

IMPLEMENT_GLOBAL_SHADER(DirectShadowSignalCS, "/Engine/Passes/Lighting/Shadows/DirectShadowSignal.hlsl", "main", Compute);
IMPLEMENT_GLOBAL_SHADER(DirectShadowSignalRGS, "/Engine/Passes/Lighting/Shadows/DirectShadowSignalPipeline.hlsl", "DirectShadowSignalRayGeneration", RayGeneration);
