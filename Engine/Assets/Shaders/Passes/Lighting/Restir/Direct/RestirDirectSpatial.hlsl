// Merges each pixel's direct reservoir with those of nearby pixels.

#include "/Engine/Passes/Lighting/Restir/Direct/RestirDirectReservoir.hlsli"

Texture2D<float4> TemporalReservoirSample;
Texture2D<float4> TemporalReservoirWeight;

RWTexture2D<float4> CurrentReservoirSample;
RWTexture2D<float4> CurrentReservoirWeight;

[numthreads(8, 8, 1)] void main(uint3 dispatchThreadId : SV_DispatchThreadID)
{
	const uint2 pixelCoord = dispatchThreadId.xy;
	const bool bIsPixelInViewport = IsPixelInViewport(pixelCoord);
	if (!bIsPixelInViewport)
	{
		return;
	}

	const GBufferSurface surface = LoadGBufferSurface(pixelCoord);
	RestirReservoir reservoir = RestirReservoirs::Load(TemporalReservoirSample, TemporalReservoirWeight, pixelCoord);
	if (surface.bValid)
	{
		reservoir = RestirReservoirs::ReuseSpatialNeighbors(reservoir, surface, pixelCoord, 0x5A71A1u, DirectReservoir::SpatialNeighborCount, TemporalReservoirSample, TemporalReservoirWeight);
	}

	CurrentReservoirSample[pixelCoord] = reservoir.PackedSample;
	CurrentReservoirWeight[pixelCoord] = RestirReservoirs::PackWeights(reservoir);
}
