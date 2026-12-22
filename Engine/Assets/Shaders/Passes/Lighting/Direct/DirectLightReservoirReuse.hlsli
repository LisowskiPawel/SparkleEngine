#ifndef SPARKLE_DIRECT_LIGHT_RESERVOIR_REUSE_HLSLI
#define SPARKLE_DIRECT_LIGHT_RESERVOIR_REUSE_HLSLI

#include "/Engine/Passes/Lighting/Direct/DirectLightReservoir.hlsli"
#include "/Engine/Passes/GBuffer/MotionVector.hlsli"

namespace DirectReservoir
{
	void ReuseTemporal(uint2 pixelCoord,
	                   uint2 extent,
	                   Surface surface,
	                   Texture2D motionVectors,
	                   Texture2D<float4> previousSamples,
	                   Texture2D<float4> previousWeights,
	                   Texture2D<float4> previousSurfaceTexture,
	                   inout Reservoir reservoir)
	{
		int2 previousPixelCoord;
		if (MotionVectors::TryReprojectHistoryPixel(pixelCoord, extent, motionVectors, previousPixelCoord))
		{
			const float4 previousSurface = previousSurfaceTexture.Load(int3(previousPixelCoord, 0));
			if (RestirReservoirCommon::AreSurfacesCompatible(surface.bValid, surface.GBuffer.NormalWorld, surface.ViewDistance, previousSurface))
			{
				const float4 samplePayload = previousSamples.Load(int3(previousPixelCoord, 0));
				const float4 weightPayload = previousWeights.Load(int3(previousPixelCoord, 0));
				const Reservoir previousReservoir = UnpackReservoir(samplePayload, weightPayload);

				uint rng = RestirReservoirCommon::BuildSeed(pixelCoord, 0x7151u);
				const float selectionSample = CommonRandom::Random01(rng);
				CombineReservoir(reservoir, previousReservoir, surface, RestirReservoirCommon::MaxTemporalM, selectionSample);
			}
		}
	}

	void ReuseSpatial(uint2 pixelCoord, uint2 extent, Surface surface, Texture2D<float4> temporalSamples, Texture2D<float4> temporalWeights, inout Reservoir reservoir)
	{
		uint rng = RestirReservoirCommon::BuildSeed(pixelCoord, 0x5A71A1u);
		const uint offsetStart = (uint)(CommonRandom::Random01(rng) * 8.0f) & 7u;
		[unroll]
		for (uint sampleIndex = 0u; sampleIndex < RestirReservoirCommon::SpatialNeighborCount; ++sampleIndex)
		{
			const int2 neighborCoord = int2(pixelCoord) + RestirReservoirCommon::SpatialOffsets[(offsetStart + sampleIndex * 2u) & 7u];
			if (!IsPixelInBounds(neighborCoord, extent))
			{
				continue;
			}

			const Surface neighborSurface = LoadSurface((uint2)neighborCoord);
			const float4 packedNeighborSurface = RestirReservoirCommon::PackSurface(neighborSurface.bValid, neighborSurface.GBuffer.NormalWorld, neighborSurface.ViewDistance);
			if (!RestirReservoirCommon::AreSurfacesCompatible(surface.bValid, surface.GBuffer.NormalWorld, surface.ViewDistance, packedNeighborSurface))
			{
				continue;
			}

			const float4 samplePayload = temporalSamples.Load(int3(neighborCoord, 0));
			const float4 weightPayload = temporalWeights.Load(int3(neighborCoord, 0));
			const Reservoir neighborReservoir = UnpackReservoir(samplePayload, weightPayload);

			const float selectionSample = CommonRandom::Random01(rng);
			CombineReservoir(reservoir, neighborReservoir, surface, RestirReservoirCommon::MaxSpatialM, selectionSample);
		}
	}
}

#endif
