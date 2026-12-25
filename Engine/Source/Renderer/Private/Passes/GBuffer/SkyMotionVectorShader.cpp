// Ties the sky motion vector shader to its shader source.

#include "Passes/GBuffer/SkyMotionVectorShader.h"

#include "RHI/Public/Shaders/GlobalShader.h"

IMPLEMENT_GLOBAL_SHADER(SkyMotionVectorCS, "/Engine/Passes/GBuffer/SkyMotionVector.hlsl", "main", Compute);
