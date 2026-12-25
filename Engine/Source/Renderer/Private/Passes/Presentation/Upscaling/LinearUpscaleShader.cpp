// Ties the linear upscale shader to its shader source.

#include "Passes/Presentation/Upscaling/LinearUpscaleShader.h"

#include "RHI/Public/Shaders/GlobalShader.h"

IMPLEMENT_GLOBAL_SHADER(LinearUpscaleCS, "/Engine/Passes/Presentation/Upscaling/LinearUpscale.hlsl", "main", Compute);
