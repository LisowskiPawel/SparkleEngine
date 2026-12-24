#include "/Engine/Passes/Lighting/Restir/Reconstruction/RayReconstructionGuides.hlsli"

[numthreads(8, 8, 1)]
void main(uint3 dispatchThreadId : SV_DispatchThreadID)
{
	uint2 extent;
	RayReconstructionRoughness.GetDimensions(extent.x, extent.y);
	const uint2 pixelCoord = dispatchThreadId.xy;
	if (any(pixelCoord >= extent))
	{
		return;
	}

	const GBufferSurface surface = LoadGBufferSurface(pixelCoord);
	if (!surface.bValid)
	{
		RayReconstructionGuides::Clear(pixelCoord);
		return;
	}

	RayReconstructionGuides::WriteSurface(pixelCoord, surface.GBuffer, SurfaceViewDirectionOrNormal(surface));
	RayReconstructionGuides::ClearSpecularHitDistance(pixelCoord);
}
