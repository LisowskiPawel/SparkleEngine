// Fills the G-buffer by tracing primary rays through the ray tracing pipeline.

#include "/Engine/RayTracing/RayTracingSceneTracePipeline.hlsli"
#include "/Engine/Passes/GBuffer/RayTracing/RayTracingGBufferTrace.hlsli"

[shader("raygeneration")]
void RayTracingGBufferRayGeneration()
{
	TraceAndStoreGBuffer(DispatchRaysIndex().xy);
}
