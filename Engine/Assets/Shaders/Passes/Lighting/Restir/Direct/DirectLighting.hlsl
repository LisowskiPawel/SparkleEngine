#include "/Engine/Passes/Lighting/Restir/Direct/RestirDirectReservoir.hlsli"

RWTexture2D<float4> DirectDiffuse;
RWTexture2D<float4> DirectSpecular;
RWTexture2D<float4> DirectSubsurface;
Texture2D<float> ShadowVisibilitySignal;
Texture2D<float4> CurrentReservoirSample;
Texture2D<float4> CurrentReservoirWeight;

[numthreads(8, 8, 1)]
void main(uint3 dispatchThreadId : SV_DispatchThreadID)
{
	const uint2 pixelCoord = dispatchThreadId.xy;
	if (!IsPixelInViewport(pixelCoord))
	{
		return;
	}

	// The graph clears the outputs, so pixels without direct light need no store.
	const GBufferSurface surface = LoadGBufferSurface(pixelCoord);
	const RestirReservoir reservoir = RestirReservoirs::Load(CurrentReservoirSample, CurrentReservoirWeight, pixelCoord);
	if (!surface.bValid || !RestirReservoirs::HasSample(reservoir))
	{
		return;
	}

	const float visibility = DirectLightingEvaluateShadows != 0u ? ShadowVisibilitySignal.Load(int3(pixelCoord, 0)) : 1.0f;
	const SurfaceLighting::Contribution lighting = DirectReservoir::EvaluateLighting(surface, reservoir.PackedSample, visibility);
	const float contributionWeight = RestirReservoirs::ContributionWeight(reservoir);
	DirectDiffuse[pixelCoord] = float4(lighting.Diffuse * contributionWeight, 1.0f);
	DirectSpecular[pixelCoord] = float4(lighting.Specular * contributionWeight, 1.0f);
	DirectSubsurface[pixelCoord] = float4(lighting.Subsurface * contributionWeight, 1.0f);
}
