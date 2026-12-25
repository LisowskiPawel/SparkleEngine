// Ties the ray tracing material shaders to their shader sources.

#include "Passes/RayTracing/RayTracingMaterialPipelineShaders.h"

#include "RHI/Public/Shaders/GlobalShader.h"

IMPLEMENT_GLOBAL_SHADER(RayTracingMaterialMiss, "/Engine/RayTracing/RayTracingMaterialPipeline.hlsl", "RayTracingMaterialMiss", Miss);
IMPLEMENT_GLOBAL_SHADER(RayTracingMaterialClosestHit, "/Engine/RayTracing/RayTracingMaterialPipeline.hlsl", "RayTracingMaterialClosestHit", ClosestHit);
IMPLEMENT_GLOBAL_SHADER(RayTracingMaterialAnyHit, "/Engine/RayTracing/RayTracingMaterialPipeline.hlsl", "RayTracingMaterialAnyHit", AnyHit);
