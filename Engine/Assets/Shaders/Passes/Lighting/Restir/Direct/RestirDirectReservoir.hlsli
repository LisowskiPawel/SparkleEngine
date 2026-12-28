// The ReSTIR direct sample: one point on one light, as a reservoir proposes it and a surface shades it.

#pragma once

#include "/Engine/Common/Color.hlsli"
#include "/Engine/Lighting/DirectLightSampling.hlsli"
#include "/Engine/Lighting/SurfaceLighting.hlsli"
#include "/Engine/Passes/Lighting/PrimaryPathSurface.hlsli"
#include "/Engine/Passes/Lighting/Restir/RestirReservoir.hlsli"

namespace DirectReservoir
{
	// The neighbour count of the unbiased algorithm (Bitterli et al. 2020, section 5).
	static const uint SpatialNeighborCount = 3u;

	// The sample lives in primary sample space, so the lighting already holds the division by the shape density.
	SurfaceBsdf::Lobes EvaluateLighting(GBufferSurface surface, float4 packedSample, float3 visibility, bool bPreviousFrame)
	{
		const LightSampling::DirectLightSample lightSample = DirectLightSampling::EvaluatePackedSample(packedSample, surface.PositionWorld, bPreviousFrame);
		const PathSurface pathSurface = MakePathSurface(surface);
		SurfaceBsdf::Lobes lighting = SurfaceLighting::EvaluateDirectLightSample(pathSurface, lightSample, visibility);

		lighting.Diffuse *= float(DirectLightingEvaluateDiffuse);
		lighting.Specular *= float(DirectLightingEvaluateSpecular);
		lighting.Subsurface *= float(DirectLightingEvaluateSubsurface);
		return lighting;
	}

	RestirReservoir BuildInitialReservoir(GBufferSurface surface, uint2 pixelCoord)
	{
		RestirReservoir reservoir = (RestirReservoir) 0;
		reservoir.SampleCount = 1.0f;

		// The strata are disjoint, and the inverse probability counts all of them that a light lies in.
		const float misWeight = 1.0f;
		const uint candidateCount = DirectLightSampling::GetCandidateCount();
		uint rng = RestirReservoirs::BuildSeed(pixelCoord, 0xC0FFEEu);

		[loop]
		for (uint candidateIndex = 0u; candidateIndex < candidateCount; ++candidateIndex)
		{
			const float candidateSample = CommonRandom::Random01(rng);
			const DirectLightSampling::Candidate candidate = DirectLightSampling::SampleCandidate(candidateIndex, candidateSample);
			const float2 surfaceSample = CommonRandom::Random02(rng);
			const float4 packedSample = DirectLightSampling::PackSample(candidate.Light, surfaceSample);

			const float targetPdf = EvaluateRestirTargetPdf(surface, packedSample, false);
			const float selection = CommonRandom::Random01(rng);
			RestirReservoirs::StreamSample(reservoir, packedSample, targetPdf, misWeight, candidate.InverseProbability, selection);
		}

		return reservoir;
	}
}

// The target is the luminance of the unshadowed lighting; the shadow ray of the final sample keeps the result
// unbiased because the target is positive wherever the shadowed lighting is.
float EvaluateRestirTargetPdf(GBufferSurface surface, float4 packedSample, bool bPreviousFrame)
{
	const SurfaceBsdf::Lobes lighting = DirectReservoir::EvaluateLighting(surface, packedSample, 1.0f.xxx, bPreviousFrame);
	const float restirTargetPdf = CommonColor::LuminanceRec709(lighting.Diffuse + lighting.Specular + lighting.Subsurface);
	return restirTargetPdf;
}
