// Merges each pixel's indirect reservoir with those of nearby pixels.

#include "/Engine/Passes/Lighting/Restir/Indirect/RestirIndirectReservoir.hlsli"

Texture2D<float4> TemporalReservoirSampleTexture;
Texture2D<float4> TemporalReservoirWeightTexture;

RWTexture2D<float4> CurrentReservoirSampleTexture;
RWTexture2D<float4> CurrentReservoirWeightTexture;

[numthreads(8, 8, 1)]
void main(uint3 dispatchThreadId : SV_DispatchThreadID)
{
	const uint2 pixelCoord = dispatchThreadId.xy;
	const bool bIsPixelInViewport = IsPixelInViewport(pixelCoord);
	if (!bIsPixelInViewport)
	{
		return;
	}

	const GBufferSurface surface = LoadGBufferSurface(pixelCoord);
	RestirReservoir reservoir = RestirReservoirs::Load(TemporalReservoirSampleTexture, TemporalReservoirWeightTexture, pixelCoord);
	if (surface.bValid)
	{
		reservoir = RestirReservoirs::ReuseSpatialNeighbors(
			reservoir,
			surface,
			pixelCoord,
			0x5A71A2u,
			IndirectReservoir::SpatialNeighborCount,
			TemporalReservoirSampleTexture,
			TemporalReservoirWeightTexture);
	}

	CurrentReservoirSampleTexture[pixelCoord] = reservoir.PackedSample;
	CurrentReservoirWeightTexture[pixelCoord] = RestirReservoirs::PackWeights(reservoir);
}
