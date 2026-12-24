#include "/Engine/Passes/Lighting/Restir/Indirect/RestirIndirectReservoir.hlsli"

RWTexture2D<float4> TemporalReservoirSampleTexture;
RWTexture2D<float4> TemporalReservoirWeightTexture;
Texture2D<float4> PreviousReservoirSampleTexture;
Texture2D<float4> PreviousReservoirWeightTexture;
Texture2D<float4> PreviousReservoirSurfaceTexture;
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
		reservoir = IndirectReservoir::BuildInitialReservoir(surface, pixelCoord);
		if (RestirIndirectTemporalReuse != 0u)
		{
			RestirReservoirs::ReuseTemporalHistory(
			    reservoir,
			    surface,
			    pixelCoord,
			    0x7E4F0A1u,
			    GBufferMotionVector,
			    PreviousReservoirSampleTexture,
			    PreviousReservoirWeightTexture,
			    PreviousReservoirSurfaceTexture);
		}
	}

	TemporalReservoirSampleTexture[pixelCoord] = reservoir.PackedSample;
	TemporalReservoirWeightTexture[pixelCoord] = RestirReservoirs::PackWeights(reservoir);
}
