#ifndef SPARKLE_RESTIR_INDIRECT_RESERVOIR_REUSE_HLSLI
#define SPARKLE_RESTIR_INDIRECT_RESERVOIR_REUSE_HLSLI

#include "/Engine/Passes/Lighting/Restir/Indirect/RestirIndirectReservoir.hlsli"
#include "/Engine/Passes/GBuffer/MotionVector.hlsli"

namespace IndirectReservoir
{
	void ReuseTemporal(RaytracingAccelerationStructure sceneTlas,
	                   uint2 pixelCoord,
	                   uint2 extent,
	                   GBufferPathSurface surface,
	                   Texture2D motionVectors,
	                   Texture2D<float4> previousSamples,
	                   Texture2D<float4> previousWeights,
	                   Texture2D<float4> previousSurfaceTexture,
	                   Texture2D skyTexture,
	                   SamplerState skySampler,
	                   inout Reservoir reservoir)
	{
		int2 previousPixelCoord;
		if (!MotionVectors::TryReprojectHistoryPixel(pixelCoord, extent, motionVectors, previousPixelCoord))
		{
			return;
		}

		const float4 previousSurface = previousSurfaceTexture.Load(int3(previousPixelCoord, 0));
		const bool bPreviousSurfaceCompatible = RestirReservoirCommon::AreSurfacesCompatible(surface.bValid, surface.GBuffer.NormalWorld, surface.ViewDistance, previousSurface);
		if (bPreviousSurfaceCompatible)
		{
			const float4 samplePayload = previousSamples.Load(int3(previousPixelCoord, 0));
			const float4 weightPayload = previousWeights.Load(int3(previousPixelCoord, 0));
			const Reservoir previous = UnpackReservoir(samplePayload, weightPayload);

			uint rng = RestirReservoirCommon::BuildSeed(pixelCoord, 0x7E4F0A1u);
			const float selectionSample = CommonRandom::Random01(rng);
			CombineReservoir(sceneTlas, reservoir, previous, surface, skyTexture, skySampler, RestirReservoirCommon::MaxTemporalM, selectionSample);
		}
	}

	void ReuseSpatial(RaytracingAccelerationStructure sceneTlas,
	                  uint2 pixelCoord,
	                  uint2 extent,
	                  GBufferPathSurface surface,
	                  Texture2D<float4> temporalSamples,
	                  Texture2D<float4> temporalWeights,
	                  Texture2D skyTexture,
	                  SamplerState skySampler,
	                  inout Reservoir reservoir)
	{
		uint rng = RestirReservoirCommon::BuildSeed(pixelCoord, 0x5A71A1u);
		const uint offsetStart = uint(CommonRandom::Random01(rng) * 8.0f) & 7u;
		[unroll]
		for (uint sampleIndex = 0u; sampleIndex < RestirReservoirCommon::SpatialNeighborCount; ++sampleIndex)
		{
			const int2 neighborCoord = int2(pixelCoord) + RestirReservoirCommon::SpatialOffsets[(offsetStart + sampleIndex * 2u) & 7u];
			if (!IsPixelInBounds(neighborCoord, extent))
			{
				continue;
			}

			const GBufferPathSurface neighborSurface = LoadGBufferPathSurface(uint2(neighborCoord));
			const float4 packedNeighborSurface = RestirReservoirCommon::PackSurface(neighborSurface.bValid, neighborSurface.GBuffer.NormalWorld, neighborSurface.ViewDistance);
			if (!RestirReservoirCommon::AreSurfacesCompatible(surface.bValid, surface.GBuffer.NormalWorld, surface.ViewDistance, packedNeighborSurface))
			{
				continue;
			}

			const float4 samplePayload = temporalSamples.Load(int3(neighborCoord, 0));
			const float4 weightPayload = temporalWeights.Load(int3(neighborCoord, 0));
			const Reservoir neighbor = UnpackReservoir(samplePayload, weightPayload);

			const float selectionSample = CommonRandom::Random01(rng);
			CombineReservoir(sceneTlas, reservoir, neighbor, surface, skyTexture, skySampler, RestirReservoirCommon::MaxSpatialM, selectionSample);
		}
	}
}

#endif
