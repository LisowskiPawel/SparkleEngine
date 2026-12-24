#include "/Engine/RayTracing/RayTracingSceneTraceInline.hlsli"
#include "/Engine/Passes/GBuffer/RayTracing/RayTracingGBufferCommon.hlsli"

[numthreads(8, 8, 1)]
void RayTracingGBufferInline(uint3 dispatchThreadId : SV_DispatchThreadID)
{
	if (IsPixelInViewport(dispatchThreadId.xy))
	{
		TraceAndStoreGBuffer(dispatchThreadId.xy);
	}
}
