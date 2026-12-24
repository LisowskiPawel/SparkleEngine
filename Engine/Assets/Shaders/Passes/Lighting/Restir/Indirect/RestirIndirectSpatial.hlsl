#include "/Engine/Passes/Lighting/Restir/Indirect/RestirIndirectReservoir.hlsli"

Texture2D<float4> TemporalReservoirSampleTexture;
Texture2D<float4> TemporalReservoirWeightTexture;
RWTexture2D<float4> CurrentReservoirSampleTexture;
RWTexture2D<float4> CurrentReservoirWeightTexture;
RWTexture2D<float4> CurrentReservoirSurfaceTexture;

[numthreads(8, 8, 1)]
void main(uint3 dispatchThreadId : SV_DispatchThreadID)
{
	const uint2 pixelCoord = dispatchThreadId.xy;
	if (!IsPixelInViewport(pixelCoord))
	{
		return;
	}

	const GBufferSurface surface = LoadGBufferSurface(pixelCoord);
	RestirReservoir reservoir = RestirReservoirs::Load(TemporalReservoirSampleTexture, TemporalReservoirWeightTexture, pixelCoord);
	if (surface.bValid && RestirIndirectSpatialReuse != 0u)
	{
		RestirReservoirs::ReuseSpatialNeighbors(reservoir, surface, pixelCoord, TemporalReservoirSampleTexture, TemporalReservoirWeightTexture);
	}

	CurrentReservoirSampleTexture[pixelCoord] = reservoir.PackedSample;
	CurrentReservoirWeightTexture[pixelCoord] = RestirReservoirs::PackWeights(reservoir);
	CurrentReservoirSurfaceTexture[pixelCoord] = RestirReservoirs::PackSurface(surface);
}
