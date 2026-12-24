#include "/Engine/Passes/Lighting/Restir/Indirect/RestirIndirectReservoir.hlsli"
#include "/Engine/Passes/Lighting/Restir/Reconstruction/RayReconstructionGuides.hlsli"

Texture2D<float4> CurrentReservoirSampleTexture;
Texture2D<float4> CurrentReservoirWeightTexture;
RWTexture2D<float4> IndirectDiffuse;
RWTexture2D<float4> IndirectSpecular;

[numthreads(8, 8, 1)]
void main(uint3 dispatchThreadId : SV_DispatchThreadID)
{
	const uint2 pixelCoord = dispatchThreadId.xy;
	if (!IsPixelInViewport(pixelCoord))
	{
		return;
	}

	// The graph clears lighting and guides, so pixels without a surface or a path need no store.
	const GBufferSurface surface = LoadGBufferSurface(pixelCoord);
	if (!surface.bValid)
	{
		return;
	}

	if (WriteRayReconstructionGuides != 0u)
	{
		RayReconstructionGuides::WriteSurface(pixelCoord, surface);
	}

	const RestirReservoir reservoir = RestirReservoirs::Load(CurrentReservoirSampleTexture, CurrentReservoirWeightTexture, pixelCoord);
	if (!RestirReservoirs::HasSample(reservoir))
	{
		return;
	}

	const PathLighting::Result path = IndirectReservoir::ReplayPath(surface, reservoir.PackedSample);
	const float contributionWeight = RestirReservoirs::ContributionWeight(reservoir);
	const float3 diffuse = path.DiffuseContribution * contributionWeight;
	const float3 specular = path.SpecularContribution * contributionWeight;
	IndirectDiffuse[pixelCoord] = float4(diffuse, any(diffuse > 0.0f) ? 1.0f : 0.0f);
	IndirectSpecular[pixelCoord] = float4(specular, any(specular > 0.0f) ? 1.0f : 0.0f);

	if (WriteRayReconstructionGuides != 0u && any(specular > 0.0f))
	{
		RayReconstructionSpecularHitDistance[pixelCoord] = path.FirstHitDistance;
	}
}
