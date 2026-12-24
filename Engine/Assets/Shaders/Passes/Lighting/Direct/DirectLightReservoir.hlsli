#ifndef SPARKLE_DIRECT_LIGHT_RESERVOIR_HLSLI
#define SPARKLE_DIRECT_LIGHT_RESERVOIR_HLSLI

#include "/Engine/Resources/ViewCameraUniformData.hlsli"

#include "/Engine/Common/Color.hlsli"
#include "/Engine/Common/Random.hlsli"
#include "/Engine/Passes/Lighting/Direct/DirectLightReservoirData.hlsli"
#include "/Engine/Passes/Lighting/Restir/RestirReservoirCommon.hlsli"
#include "/Engine/Lighting/SurfaceLighting.hlsli"
#include "/Engine/Passes/GBuffer/GBufferUtils.hlsli"

namespace DirectReservoir
{

	SurfaceLighting::Surface BuildLightingSurface(GBufferData gBuffer, float3 viewDirWorld, bool bEvaluateSubsurface)
	{
		SurfaceLighting::Surface lightingSurface = {
		    viewDirWorld,
		    gBuffer.NormalWorld,
		    gBuffer.BaseColor,
		    gBuffer.Roughness,
		    gBuffer.Metallic,
		    gBuffer.DielectricF0,
		    gBuffer.SubsurfaceColor,
		    gBuffer.SubsurfaceStrength,
		    DirectLightingEvaluateDiffuse != 0u,
		    DirectLightingEvaluateSpecular != 0u,
		    bEvaluateSubsurface};

		return lightingSurface;
	}

	float EvaluateTargetPdf(GBufferSurface surface, DirectLightSampling::LightId light, float2 shapeSample)
	{
		const LightSampling::DirectLightSample lightSample = DirectLightSampling::SampleDirectLight(light, surface.PositionWorld, shapeSample);

		const bool bEvaluateSubsurface = DirectLightingEvaluateSubsurface != 0u && HasSubsurface(surface.GBuffer);
		const SurfaceLighting::Surface lightingSurface = BuildLightingSurface(surface.GBuffer, surface.ViewDirectionWorld, bEvaluateSubsurface);

		const SurfaceLighting::Contribution contribution = SurfaceLighting::EvaluateDirectLightSample(lightingSurface, lightSample, 1.0f);

		const float3 positiveRadiance = max(contribution.Diffuse + contribution.Specular + contribution.Subsurface, 0.0f.xxx);
		return CommonColor::LuminanceRec709(positiveRadiance);
	}

	SurfaceLighting::Contribution EvaluateSelectedLighting(uint2 pixelCoord, GBufferData gBuffer, Reservoir reservoir, float visibility)
	{
		const float3 positionWorld = ReconstructGBufferWorldPosition(pixelCoord, gBuffer.SceneDepth);
		const float3 viewDirWorld = normalize(Position - positionWorld);

		SurfaceLighting::Contribution directLighting = (SurfaceLighting::Contribution) 0;

		const bool bEvaluateSubsurface = DirectLightingEvaluateSubsurface != 0u && HasSubsurface(gBuffer);
		if (!HasSelectedLight(reservoir))
		{
			return directLighting;
		}

		const LightSampling::DirectLightSample lightSample = DirectLightSampling::SampleDirectLight(reservoir.Light, positionWorld, reservoir.ShapeSample);
		const float reservoirWeight = RestirReservoirCommon::NormalizeWeight(reservoir.Weights, MinPdf);
		if (!lightSample.bValid || reservoirWeight <= 0.0f)
		{
			return directLighting;
		}

		const SurfaceLighting::Surface lightingSurface = BuildLightingSurface(gBuffer, viewDirWorld, bEvaluateSubsurface);

		const SurfaceLighting::Contribution contribution = SurfaceLighting::EvaluateDirectLightSample(lightingSurface, lightSample, visibility);

		directLighting.Diffuse = contribution.Diffuse * reservoirWeight;
		directLighting.Specular = contribution.Specular * reservoirWeight;
		directLighting.Subsurface = contribution.Subsurface * reservoirWeight;
		return directLighting;
	}

	void StreamWeightedSample(inout Reservoir reservoir, DirectLightSampling::LightId light, float2 shapeSample, float targetPdf, float sourcePdf, float random)
	{
		reservoir.Weights.SampleCount += 1.0f;
		if (targetPdf <= MinPdf || sourcePdf <= MinPdf)
		{
			return;
		}

		const float sampleWeight = targetPdf / sourcePdf;
		const bool bSelected = RestirReservoirCommon::SelectWeightedCandidate(reservoir.Weights, sampleWeight, targetPdf, random);
		if (bSelected)
		{
			reservoir.Light = light;
			reservoir.ShapeSample = shapeSample;
		}
	}

	void CombineReservoir(inout Reservoir reservoir, Reservoir candidateReservoir, GBufferSurface surface, float maxM, float random)
	{
		const float acceptedM = RestirReservoirCommon::AccumulateHistoryCount(reservoir.Weights, candidateReservoir.Weights, maxM);
		if (!HasSelectedLight(candidateReservoir))
		{
			return;
		}

		const float targetPdf = EvaluateTargetPdf(surface, candidateReservoir.Light, candidateReservoir.ShapeSample);
		const bool bRejectSmallWeights = true;
		const bool bSelected = RestirReservoirCommon::SelectReusedHistory(reservoir.Weights, candidateReservoir.Weights, acceptedM, targetPdf, MinPdf, bRejectSmallWeights, random);
		if (bSelected)
		{
			reservoir.Light = candidateReservoir.Light;
			reservoir.ShapeSample = candidateReservoir.ShapeSample;
		}
	}

	Reservoir BuildInitialReservoir(GBufferSurface surface, uint2 pixelCoord)
	{
		Reservoir reservoir = (Reservoir) 0;
		if (!surface.bValid)
		{
			return reservoir;
		}

		const uint lightCount = DirectLightSampling::GetDirectLightCount();
		if (lightCount == 0u)
		{
			reservoir.Weights.SampleCount = float(RestirReservoirCommon::InitialCandidateCount);
			return reservoir;
		}

		const float sourcePdf = rcp(float(lightCount));
		uint rng = RestirReservoirCommon::BuildSeed(pixelCoord, 0xC0FFEEu);
		[unroll]
		for (uint candidateIndex = 0u; candidateIndex < RestirReservoirCommon::InitialCandidateCount; ++candidateIndex)
		{
			const float lightSelectionSample = CommonRandom::Random01(rng);
			const DirectLightSampling::LightId light = DirectLightSampling::SampleUniformLight(lightCount, lightSelectionSample);
			const float2 shapeSample = CommonRandom::Random02(rng);
			const float targetPdf = EvaluateTargetPdf(surface, light, shapeSample);
			const float reservoirSelectionSample = CommonRandom::Random01(rng);
			StreamWeightedSample(reservoir, light, shapeSample, targetPdf, sourcePdf, reservoirSelectionSample);
		}

		return reservoir;
	}
}

#endif
