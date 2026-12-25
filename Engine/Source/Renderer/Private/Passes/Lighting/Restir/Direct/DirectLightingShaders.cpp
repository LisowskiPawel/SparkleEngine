// Ties the direct lighting shaders to their shader sources.

#include "Passes/Lighting/Restir/Direct/DirectLightingShaders.h"

#include "RHI/Public/Shaders/GlobalShader.h"

IMPLEMENT_GLOBAL_SHADER(RestirDirectTemporalCS, "/Engine/Passes/Lighting/Restir/Direct/RestirDirectTemporal.hlsl", "main", Compute);
IMPLEMENT_GLOBAL_SHADER(RestirDirectSpatialCS, "/Engine/Passes/Lighting/Restir/Direct/RestirDirectSpatial.hlsl", "main", Compute);
IMPLEMENT_GLOBAL_SHADER(DirectLightingCS, "/Engine/Passes/Lighting/Restir/Direct/DirectLighting.hlsl", "main", Compute);
