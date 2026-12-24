#include "/Engine/Passes/Lighting/Direct/DirectLightReservoir.hlsli"

Texture2D<float4> TemporalReservoirSample;
Texture2D<float4> TemporalReservoirWeight;
RWTexture2D<float4> CurrentReservoirSample;
RWTexture2D<float4> CurrentReservoirWeight;
RWTexture2D<float4> CurrentReservoirSurface;

[numthreads(8, 8, 1)]
void main(uint3 dispatchThreadId : SV_DispatchThreadID)
{
	uint2 extent;
	CurrentReservoirSample.GetDimensions(extent.x, extent.y);

	const uint2 pixelCoord = dispatchThreadId.xy;
	if (any(pixelCoord >= extent))
	{
		return;
	}

	const GBufferSurface surface = LoadGBufferSurface(pixelCoord);
	DirectReservoir::Reservoir reservoir = (DirectReservoir::Reservoir) 0;
	if (surface.bValid)
	{
		const float4 samplePayload = TemporalReservoirSample.Load(int3(pixelCoord, 0));
		const float4 weightPayload = TemporalReservoirWeight.Load(int3(pixelCoord, 0));
		reservoir = DirectReservoir::UnpackReservoir(samplePayload, weightPayload);
		uint rng = RestirReservoirCommon::BuildSeed(pixelCoord, 0x5A71A1u);
		const uint offsetStart = uint(CommonRandom::Random01(rng) * 8.0f) & 7u;
		[unroll]
		for (uint sampleIndex = 0u; sampleIndex < RestirReservoirCommon::SpatialNeighborCount; ++sampleIndex)
		{
			int3 neighborTexel;
			if (!RestirReservoirCommon::FindSpatialNeighbor(pixelCoord, extent, surface, offsetStart, sampleIndex, neighborTexel))
			{
				continue;
			}

			const float4 neighborSample = TemporalReservoirSample.Load(neighborTexel);
			const float4 neighborWeight = TemporalReservoirWeight.Load(neighborTexel);
			const DirectReservoir::Reservoir neighbor = DirectReservoir::UnpackReservoir(neighborSample, neighborWeight);
			const float selectionSample = CommonRandom::Random01(rng);
			DirectReservoir::CombineReservoir(reservoir, neighbor, surface, RestirReservoirCommon::MaxSpatialM, selectionSample);
		}
	}

	CurrentReservoirSample[pixelCoord] = DirectReservoir::PackReservoirSample(reservoir);
	CurrentReservoirWeight[pixelCoord] = RestirReservoirCommon::PackWeights(reservoir.Weights);
	CurrentReservoirSurface[pixelCoord] = RestirReservoirCommon::PackSurface(surface);
}
