// Ties the ray reconstruction surface guides shader to its shader source.

#include "Passes/Lighting/Restir/Reconstruction/RayReconstructionSurfaceGuidesShader.h"

#include "RHI/Public/Shaders/GlobalShader.h"

IMPLEMENT_GLOBAL_SHADER(RayReconstructionSurfaceGuidesCS, "/Engine/Passes/Lighting/Restir/Reconstruction/RayReconstructionSurfaceGuides.hlsl", "main", Compute);
