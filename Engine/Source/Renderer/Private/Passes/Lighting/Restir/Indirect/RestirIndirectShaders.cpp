// Ties the ReSTIR indirect shaders to their shader sources.

#include "Passes/Lighting/Restir/Indirect/RestirIndirectShaders.h"

#include "RHI/Public/Shaders/GlobalShader.h"

IMPLEMENT_GLOBAL_SHADER(RestirIndirectTemporalCS, "/Engine/Passes/Lighting/Restir/Indirect/RestirIndirectTemporal.hlsl", "main", Compute);
IMPLEMENT_GLOBAL_SHADER(RestirIndirectSpatialCS, "/Engine/Passes/Lighting/Restir/Indirect/RestirIndirectSpatial.hlsl", "main", Compute);
IMPLEMENT_GLOBAL_SHADER(RestirIndirectResolveCS, "/Engine/Passes/Lighting/Restir/Indirect/RestirIndirectResolve.hlsl", "main", Compute);
