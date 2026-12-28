// Resolves direct light visibility through the ray tracing pipeline.

#include "/Engine/RayTracing/RayTracingSceneTracePipeline.hlsli"
#include "/Engine/Passes/Lighting/Shadows/DirectShadowSignalTrace.hlsli"

[shader("raygeneration")]
void DirectShadowSignalRayGeneration()
{
	TraceAndStoreDirectShadowSignal(DispatchRaysIndex().xy);
}
