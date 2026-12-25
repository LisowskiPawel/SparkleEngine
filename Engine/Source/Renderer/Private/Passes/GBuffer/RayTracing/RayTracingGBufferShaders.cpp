// Ties the ray-traced GBuffer shaders to their shader sources.

#include "Passes/GBuffer/RayTracing/RayTracingGBufferShaders.h"

#include "RHI/Public/Shaders/GlobalShader.h"

IMPLEMENT_GLOBAL_SHADER(RayTracingGBufferInlineCS, "/Engine/Passes/GBuffer/RayTracing/RayTracingGBufferInline.hlsl", "RayTracingGBufferInline", Compute);
IMPLEMENT_GLOBAL_SHADER(RayTracingGBufferRGS, "/Engine/Passes/GBuffer/RayTracing/RayTracingGBufferPipeline.hlsl", "RayTracingGBufferRayGeneration", RayGeneration);
