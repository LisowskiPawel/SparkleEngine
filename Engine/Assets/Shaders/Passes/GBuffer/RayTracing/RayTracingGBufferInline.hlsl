// Fills the G-buffer by tracing primary rays inline from a compute dispatch.

#include "/Engine/RayTracing/RayTracingSceneTraceInline.hlsli"
#include "/Engine/Passes/GBuffer/RayTracing/RayTracingGBufferTrace.hlsli"

[numthreads(8, 8, 1)] void RayTracingGBufferInline(uint3 dispatchThreadId : SV_DispatchThreadID)
{
	const bool bIsPixelInViewport = IsPixelInViewport(dispatchThreadId.xy);
	if (bIsPixelInViewport)
	{
		TraceAndStoreGBuffer(dispatchThreadId.xy);
	}
}
