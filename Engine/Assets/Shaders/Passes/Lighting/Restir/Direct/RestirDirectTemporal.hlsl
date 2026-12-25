#include "/Engine/Passes/Lighting/Restir/Direct/RestirDirectReservoir.hlsli"

RWTexture2D<float4> TemporalReservoirSample;
RWTexture2D<float4> TemporalReservoirWeight;
Texture2D<float4> PreviousReservoirSample;
Texture2D<float4> PreviousReservoirWeight;
Texture2D<float4> PreviousReservoirSurface;
Texture2D GBufferMotionVector;

[numthreads(8, 8, 1)]
void main(uint3 dispatchThreadId : SV_DispatchThreadID)
{
	const uint2 pixelCoord = dispatchThreadId.xy;
	if (!IsPixelInViewport(pixelCoord))
	{
		return;
	}

	const GBufferSurface surface = LoadGBufferSurface(pixelCoord);
	RestirReservoir reservoir = (RestirReservoir) 0;
	if (surface.bValid)
	{
		reservoir = DirectReservoir::BuildInitialReservoir(surface, pixelCoord);
		RestirReservoirs::ReuseTemporalHistory(reservoir, surface, pixelCoord, 0x7151u, GBufferMotionVector, PreviousReservoirSample, PreviousReservoirWeight, PreviousReservoirSurface);
	}

	TemporalReservoirSample[pixelCoord] = reservoir.PackedSample;
	TemporalReservoirWeight[pixelCoord] = RestirReservoirs::PackWeights(reservoir);
}
