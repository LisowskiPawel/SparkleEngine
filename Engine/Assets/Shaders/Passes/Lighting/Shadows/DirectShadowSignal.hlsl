// Resolves direct light visibility with inline ray queries from a compute dispatch.

#include "/Engine/RayTracing/RayTracingSceneTraceInline.hlsli"
#include "/Engine/Passes/Lighting/Shadows/DirectShadowSignalTrace.hlsli"

[numthreads(8, 8, 1)]
void main(uint3 dispatchThreadId : SV_DispatchThreadID)
{
	const bool bIsPixelInViewport = IsPixelInViewport(dispatchThreadId.xy);
	if (bIsPixelInViewport)
	{
		TraceAndStoreDirectShadowSignal(dispatchThreadId.xy);
	}
}
