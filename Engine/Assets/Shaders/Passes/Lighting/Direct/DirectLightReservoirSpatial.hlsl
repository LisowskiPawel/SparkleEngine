#include "/Engine/Passes/Lighting/Direct/DirectLightReservoirReuse.hlsli"

Texture2D<float4> TemporalReservoirSample;
Texture2D<float4> TemporalReservoirWeight;
RWTexture2D<float4> CurrentReservoirSample;
RWTexture2D<float4> CurrentReservoirWeight;
RWTexture2D<float4> CurrentReservoirSurface;

[numthreads(8, 8, 1)]
void main(uint3 dispatchThreadId : SV_DispatchThreadID)
{
	uint width = 0;
	uint height = 0;
	CurrentReservoirSample.GetDimensions(width, height);

	const uint2 pixelCoord = dispatchThreadId.xy;
	if (pixelCoord.x >= width || pixelCoord.y >= height)
	{
		return;
	}

	const DirectReservoir::Surface surface = DirectReservoir::LoadSurface(pixelCoord);
	DirectReservoir::Reservoir reservoir = DirectReservoir::EmptyReservoir();
	if (surface.bValid)
	{
		const float4 samplePayload = TemporalReservoirSample.Load(int3(pixelCoord, 0));
		const float4 weightPayload = TemporalReservoirWeight.Load(int3(pixelCoord, 0));
		reservoir = DirectReservoir::UnpackReservoir(samplePayload, weightPayload);
		DirectReservoir::ReuseSpatial(pixelCoord, uint2(width, height), surface, TemporalReservoirSample, TemporalReservoirWeight, reservoir);
	}

	CurrentReservoirSample[pixelCoord] = DirectReservoir::PackReservoirSample(reservoir);
	CurrentReservoirWeight[pixelCoord] = RestirReservoirCommon::PackWeights(reservoir.Weights);
	CurrentReservoirSurface[pixelCoord] = RestirReservoirCommon::PackSurface(surface.bValid, surface.GBuffer.NormalWorld, surface.ViewDistance);
}
