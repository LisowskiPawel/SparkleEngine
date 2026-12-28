// Shades every pixel with the light sample its direct reservoir chose.

#include "/Engine/Passes/Lighting/Restir/Direct/RestirDirectReservoir.hlsli"

RWTexture2D<float4> DirectDiffuse;
RWTexture2D<float4> DirectSpecular;
RWTexture2D<float4> DirectSubsurface;

Texture2D<float4> ShadowVisibilitySignal;
Texture2D<float4> CurrentReservoirSample;
Texture2D<float4> CurrentReservoirWeight;

[numthreads(8, 8, 1)]
void main(uint3 dispatchThreadId : SV_DispatchThreadID)
{
	const uint2 pixelCoord = dispatchThreadId.xy;
	const bool bIsPixelInViewport = IsPixelInViewport(pixelCoord);
	if (!bIsPixelInViewport)
	{
		return;
	}

	// The graph clears the outputs, so pixels without direct light need no store.
	const GBufferSurface surface = LoadGBufferSurface(pixelCoord);
	const RestirReservoir reservoir = RestirReservoirs::Load(CurrentReservoirSample, CurrentReservoirWeight, pixelCoord);
	const bool bMissingSample = !surface.bValid || !RestirReservoirs::HasSample(reservoir);
	if (bMissingSample)
	{
		return;
	}

	const float3 visibility = DirectLightingEvaluateShadows != 0u ? ShadowVisibilitySignal.Load(int3(pixelCoord, 0)).rgb : 1.0f.xxx;
	const SurfaceBsdf::Lobes lighting = DirectReservoir::EvaluateLighting(surface, reservoir.PackedSample, visibility, false);
	const float contributionWeight = RestirReservoirs::ContributionWeight(reservoir);

	DirectDiffuse[pixelCoord] = float4(lighting.Diffuse * contributionWeight, 1.0f);
	DirectSpecular[pixelCoord] = float4(lighting.Specular * contributionWeight, 1.0f);
	DirectSubsurface[pixelCoord] = float4(lighting.Subsurface * contributionWeight, 1.0f);
}
