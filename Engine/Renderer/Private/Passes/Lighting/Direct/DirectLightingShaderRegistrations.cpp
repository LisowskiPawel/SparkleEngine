#include "PCH.h"

#include "Passes/Lighting/Direct/DirectLightingShaders.h"

IMPLEMENT_GLOBAL_SHADER(DirectLightReservoirTemporalCS, "/Engine/Passes/Lighting/Direct/DirectLightReservoirTemporal.hlsl", "main", Compute);
IMPLEMENT_GLOBAL_SHADER(DirectLightReservoirSpatialCS, "/Engine/Passes/Lighting/Direct/DirectLightReservoirSpatial.hlsl", "main", Compute);
IMPLEMENT_GLOBAL_SHADER(DirectLightingCS, "/Engine/Passes/Lighting/Direct/DirectLighting.hlsl", "main", Compute);
