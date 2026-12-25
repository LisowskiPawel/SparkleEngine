// Ties the lighting composite shader to its shader source.

#include "Passes/Lighting/LightingCompositeShader.h"

#include "RHI/Public/Shaders/GlobalShader.h"

IMPLEMENT_GLOBAL_SHADER(LightingCompositeCS, "/Engine/Passes/Lighting/LightingComposite.hlsl", "main", Compute);
