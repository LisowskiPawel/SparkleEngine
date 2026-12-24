#include "/Engine/Passes/Lighting/Restir/Reconstruction/RayReconstructionGuides.hlsli"

[numthreads(8, 8, 1)]
void main(uint3 dispatchThreadId : SV_DispatchThreadID)
{
	const uint2 pixelCoord = dispatchThreadId.xy;
	const GBufferSurface surface = LoadGBufferSurface(pixelCoord);
	if (surface.bValid)
	{
		// Without indirect transport there is no specular hit to report.
		RayReconstructionGuides::WriteSurface(pixelCoord, surface);
		RayReconstructionSpecularHitDistance[pixelCoord] = 0.0f;
	}
}
