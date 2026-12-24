#pragma once

#include "/Engine/Common/Color.hlsli"
#include "/Engine/Common/Random.hlsli"
#include "/Engine/Lighting/PackedLightSample.hlsli"
#include "/Engine/Lighting/SurfaceLighting.hlsli"
#include "/Engine/Passes/Lighting/Restir/RestirReservoirCommon.hlsli"

namespace DirectReservoir
{
	SurfaceLighting::Contribution EvaluateLighting(GBufferSurface surface, float4 packedSample, float visibility)
	{
		const LightSampling::DirectLightSample lightSample = PackedLightSample::Evaluate(packedSample, surface.PositionWorld);
		SurfaceLighting::Contribution lighting = SurfaceLighting::EvaluateDirectLightSample(surface.Material, surface.NormalWorld, surface.ViewDirectionWorld, lightSample, visibility);
		lighting.Diffuse *= float(DirectLightingEvaluateDiffuse);
		lighting.Specular *= float(DirectLightingEvaluateSpecular);
		lighting.Subsurface *= float(DirectLightingEvaluateSubsurface);
		return lighting;
	}

	RestirReservoir BuildInitialReservoir(GBufferSurface surface, uint2 pixelCoord)
	{
		RestirReservoir reservoir = (RestirReservoir) 0;
		const uint lightCount = DirectLightSampling::GetDirectLightCount();
		if (lightCount == 0u)
		{
			reservoir.SampleCount = float(RestirReservoirs::InitialCandidateCount);
			return reservoir;
		}

		uint rng = RestirReservoirs::BuildSeed(pixelCoord, 0xC0FFEEu);

		[unroll]
		for (uint candidateIndex = 0u; candidateIndex < RestirReservoirs::InitialCandidateCount; ++candidateIndex)
		{
			const DirectLightSampling::LightId light = DirectLightSampling::SampleUniformLight(lightCount, CommonRandom::Random01(rng));
			const float4 candidate = PackedLightSample::Pack(light, CommonRandom::Random02(rng));
			const float targetPdf = EvaluateRestirTargetPdf(surface, candidate);
			RestirReservoirs::StreamSample(reservoir, candidate, targetPdf, float(lightCount), 1.0f, CommonRandom::Random01(rng));
		}
		return reservoir;
	}
}

float EvaluateRestirTargetPdf(GBufferSurface surface, float4 packedSample)
{
	const SurfaceLighting::Contribution lighting = DirectReservoir::EvaluateLighting(surface, packedSample, 1.0f);
	return CommonColor::LuminanceRec709(lighting.Diffuse + lighting.Specular + lighting.Subsurface);
}
