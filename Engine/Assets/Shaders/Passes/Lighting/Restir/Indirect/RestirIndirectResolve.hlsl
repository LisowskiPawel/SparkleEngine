// Shades every pixel with the light path its indirect reservoir chose.

#include "/Engine/Passes/Lighting/Restir/Indirect/RestirIndirectReservoir.hlsli"

Texture2D<float4> CurrentReservoirSampleTexture;
Texture2D<float4> CurrentReservoirWeightTexture;

RWTexture2D<float4> IndirectDiffuse;
RWTexture2D<float4> IndirectSpecular;

[numthreads(8, 8, 1)] void main(uint3 dispatchThreadId : SV_DispatchThreadID)
{
	const uint2 pixelCoord = dispatchThreadId.xy;
	const bool bIsPixelInViewport = IsPixelInViewport(pixelCoord);
	if (!bIsPixelInViewport)
	{
		return;
	}

	// The graph clears the lighting, so pixels without a surface or a path need no store.
	const GBufferSurface surface = IndirectReservoir::LoadStartingSurface(pixelCoord);
	if (!surface.bValid)
	{
		return;
	}

	const RestirReservoir reservoir = RestirReservoirs::Load(CurrentReservoirSampleTexture, CurrentReservoirWeightTexture, pixelCoord);
	const bool bHasSample = RestirReservoirs::HasSample(reservoir);
	if (!bHasSample)
	{
		return;
	}

	const PathLighting::Result path = IndirectReservoir::ReplayPath(surface, reservoir.PackedSample);
	const float contributionWeight = RestirReservoirs::ContributionWeight(reservoir);
	const float3 diffuse = path.DiffuseContribution * contributionWeight;
	const float3 specular = path.SpecularContribution * contributionWeight;

	IndirectDiffuse[pixelCoord] = float4(diffuse, 0.0f);
	IndirectSpecular[pixelCoord] = float4(specular, any(specular > 0.0f) ? path.SpecularHitDistance : 0.0f);
}
