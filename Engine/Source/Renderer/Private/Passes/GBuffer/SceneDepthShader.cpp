// Ties the scene depth shader to its shader source.

#include "Passes/GBuffer/SceneDepthShader.h"

#include "RHI/Public/Shaders/GlobalShader.h"

IMPLEMENT_GLOBAL_SHADER(SceneDepthCS, "/Engine/Passes/GBuffer/SceneDepth.hlsl", "main", Compute);
