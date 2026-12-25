#include "/Engine/Passes/Lighting/Restir/Direct/RestirDirectReservoir.hlsli"

Texture2D<float4> TemporalReservoirSample;
Texture2D<float4> TemporalReservoirWeight;
RWTexture2D<float4> CurrentReservoirSample;
RWTexture2D<float4> CurrentReservoirWeight;
RWTexture2D<float4> CurrentReservoirSurface;

[numthreads(8, 8, 1)]
void main(uint3 dispatchThreadId : SV_DispatchThreadID)
{
	const uint2 pixelCoord = dispatchThreadId.xy;
	if (!IsPixelInViewport(pixelCoord))
	{
		return;
	}

	const GBufferSurface surface = LoadGBufferSurface(pixelCoord);
	RestirReservoir reservoir = RestirReservoirs::Load(TemporalReservoirSample, TemporalReservoirWeight, pixelCoord);
	if (surface.bValid)
	{
		RestirReservoirs::ReuseSpatialNeighbors(reservoir, surface, pixelCoord, TemporalReservoirSample, TemporalReservoirWeight);
	}

	CurrentReservoirSample[pixelCoord] = reservoir.PackedSample;
	CurrentReservoirWeight[pixelCoord] = RestirReservoirs::PackWeights(reservoir);
	CurrentReservoirSurface[pixelCoord] = RestirReservoirs::PackSurface(surface);
}
