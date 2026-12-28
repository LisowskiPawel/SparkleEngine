// Traces one light path from a surface the camera sees and gathers the radiance it carries back, split by the primary lobe.

#pragma once

#include "/Engine/Common/Color.hlsli"
#include "/Engine/Common/Random.hlsli"
#include "/Engine/Lighting/DirectLightSampling.hlsli"
#include "/Engine/Lighting/Sky.hlsli"
#include "/Engine/Lighting/SurfaceLighting.hlsli"
#include "/Engine/Passes/GBuffer/GBufferSurface.hlsli"
#include "/Engine/Passes/Lighting/PrimaryPathSurface.hlsli"
#include "/Engine/RayTracing/RayTracingSceneTraceInline.hlsli"
#include "/Engine/RayTracing/Shadows/RayTracedShadowTrace.hlsli"
#include "/Engine/RayTracing/SolidTransport.hlsli"
#include "/Engine/RayTracing/SurfaceBsdfSampling.hlsli"

Texture2D SkyTexture;
Texture2D SecondSkyTexture;
SamplerState SamplerLinearNoMipWrapClampClamp;
RaytracingAccelerationStructure SceneTlas;

namespace PathLighting
{
	// Names the random stream of one path, so a reservoir can store it and any surface can replay it.
	struct Seed
	{
		uint2 PixelCoord;
		uint FrameIndex;
		// Tells the surfaces of one pixel apart: zero for the opaque one, another number for each transparent instance.
		uint SurfaceIndex;
	};

	struct ScatterSamples
	{
		float Lobe;
		float2 Direction;
		float Roulette;
	};

	static const uint ScatterStreamKey = 0x4C495450u;
	static const uint LightStreamKey = 0x5448474Cu;
	// Stands for the surface the path starts from where a stream asks for a bounce.
	static const uint StartingSurface = 0xFFFFu;
	// The distance of a ray that leaves the scene: the largest one a half-float texture can hold.
	static const float SkyHitDistance = 65504.0f;

	uint4 GenerateWords(Seed seed, uint2 key)
	{
		const uint4 counter = uint4(seed.PixelCoord, seed.FrameIndex, seed.SurfaceIndex);
		return CommonRandom::Philox4x32(counter, key);
	}

	ScatterSamples GenerateScatterSamples(Seed seed, uint bounceIndex)
	{
		const uint2 key = uint2(bounceIndex, ScatterStreamKey);
		const uint4 words = GenerateWords(seed, key);
		const float lobe = CommonRandom::OpenUnitInterval(words.x);
		const float2 direction = float2(CommonRandom::OpenUnitInterval(words.y), CommonRandom::OpenUnitInterval(words.z));
		const ScatterSamples samples = {lobe, direction, CommonRandom::OpenUnitInterval(words.w)};
		return samples;
	}

	struct LightSamples
	{
		float Candidate;
		float2 Shape;
		float Selection;
	};

	LightSamples GenerateLightSamples(Seed seed, uint bounceIndex, uint candidateIndex)
	{
		const uint2 key = uint2(bounceIndex | (candidateIndex << 16u), LightStreamKey);
		const uint4 words = GenerateWords(seed, key);
		const float candidate = CommonRandom::OpenUnitInterval(words.x);
		const float2 shape = float2(CommonRandom::OpenUnitInterval(words.y), CommonRandom::OpenUnitInterval(words.z));
		const LightSamples samples = {candidate, shape, CommonRandom::OpenUnitInterval(words.w)};
		return samples;
	}

	// A path survives with the probability of its brightest throughput channel from the third bounce on, and a
	// survivor is divided by that probability, which keeps the estimate unbiased (PBRT-v4 13.4, PathIntegrator::Li).
	float RussianRouletteSurvivalProbability(float3 throughput, uint bounceIndex)
	{
		if (bounceIndex < 2u)
		{
			return 1.0f;
		}

		return saturate(max(max(throughput.r, throughput.g), throughput.b));
	}

	// From inside a solid the way to a light bends, so a straight connection finds none. Scattered rays still find what is
	// traced geometry; the light of the others, a caustic, is left out.
	bool ConnectsToLights(PathSurface surface)
	{
		return !surface.Material.bRefractive || surface.Interior.IsEmpty();
	}

	// Direct light at a surface: the candidates are resampled by the light they would add without shadows, and one shadow
	// ray tests the chosen one (Talbot et al. 2005, "Importance Resampling for Global Illumination").
	float3 SampleDirectLighting(PathSurface surface, Seed seed, uint bounceIndex)
	{
		if (!ConnectsToLights(surface))
		{
			return 0.0f.xxx;
		}

		LightSampling::DirectLightSample chosenSample = (LightSampling::DirectLightSample) 0;
		float3 chosenReflection = 0.0f.xxx;
		float weightSum = 0.0f;
		const uint candidateCount = DirectLightSampling::GetCandidateCount();

		[loop]
		for (uint candidateIndex = 0u; candidateIndex < candidateCount; ++candidateIndex)
		{
			const LightSamples random = GenerateLightSamples(seed, bounceIndex, candidateIndex);
			const DirectLightSampling::Candidate candidate = DirectLightSampling::SampleCandidate(candidateIndex, random.Candidate);
			const LightSampling::DirectLightSample sample = DirectLightSampling::SampleLight(candidate.Light, surface.PositionWorld, random.Shape);
			const SurfaceBsdf::Lobes lobes = SurfaceLighting::EvaluateDirectLightSample(surface, sample, 1.0f.xxx);
			const float3 reflection = (lobes.Diffuse + lobes.Specular + lobes.Subsurface) * candidate.InverseProbability;
			const float weight = CommonColor::LuminanceRec709(reflection);
			weightSum += weight;
			if (random.Selection * weightSum < weight)
			{
				chosenSample = sample;
				chosenReflection = reflection / weight;
			}
		}

		const bool bTraceShadow = weightSum > 0.0f && PathTraceShadows != 0u;
		const float3 litSideNormalWorld = SurfaceLighting::LitSideNormal(surface.NormalWorld, surface.GeometricNormalWorld, chosenSample.DirectionWorld);
		const float3 shadowOffset = litSideNormalWorld * surface.PositionError;
		const float3 visibility = bTraceShadow ? TraceDirectLightVisibility(SceneTlas, surface.PositionWorld, shadowOffset, chosenSample, surface.Interior) : 1.0f.xxx;
		return chosenReflection * weightSum * visibility;
	}

	struct Result
	{
		float3 DiffuseContribution;
		float3 SpecularContribution;
		// How far the reflection on the primary surface travels; zero for a path that its diffuse lobe started
		// (DLSS-RR Integration Guide, section 3.4.9).
		float SpecularHitDistance;
	};

	// The viewer stands in air.
	PathSurface MakeStartingSurface(GBufferSurface primarySurface)
	{
		PathSurface surface = MakePathSurface(primarySurface);
		// Transparent layers that a ray found are placed more exactly and use the same bound.
		surface.PositionError = GBufferPositionError(primarySurface.PositionWorld, primarySurface.NormalWorld);
		if (surface.Material.bRefractive)
		{
			surface.InteriorBehind.Enter(primarySurface.MaterialSlot);
			surface.Material.Eta = surface.Interior.GetIndexOfRefraction() / surface.InteriorBehind.GetIndexOfRefraction();
		}
		return surface;
	}

	Result TraceSurfacePath(PathSurface surface, Seed seed)
	{
		Result result = {0.0f.xxx, 0.0f.xxx, 0.0f};
		// The primary lobe that starts the path owns everything it gathers later.
		float3 diffuseThroughput = 1.0f.xxx;
		float3 specularThroughput = 1.0f.xxx;
		// Whether every vertex so far passed the image on: the primary reflection and then smooth glass only.
		bool bSpecularChain = true;

		[loop]
		for (uint bounceIndex = 0u; bounceIndex < PathBounceCount; ++bounceIndex)
		{
			const bool bPrimaryBounce = bounceIndex == 0u;
			const ScatterSamples random = GenerateScatterSamples(seed, bounceIndex);
			SurfaceBsdf::DirectionSample scatter = SurfaceBsdf::Sample(surface, random.Lobe, random.Direction);
			if (bPrimaryBounce)
			{
				scatter.DiffuseThroughput *= float(PathEvaluateDiffuse != 0u);
				scatter.SpecularThroughput *= float(PathEvaluateSpecular != 0u);
			}
			bSpecularChain = bSpecularChain && scatter.bSpecularLobe;

			const float3 bounceThroughput = scatter.DiffuseThroughput + scatter.SpecularThroughput;
			if (!any(bounceThroughput > 0.0f))
			{
				break;
			}
			diffuseThroughput *= bPrimaryBounce ? scatter.DiffuseThroughput : bounceThroughput;
			specularThroughput *= bPrimaryBounce ? scatter.SpecularThroughput : bounceThroughput;

			const float survivalProbability = RussianRouletteSurvivalProbability(diffuseThroughput + specularThroughput, bounceIndex);
			if (random.Roulette > survivalProbability)
			{
				break;
			}
			diffuseThroughput /= survivalProbability;
			specularThroughput /= survivalProbability;

			const RayDesc ray = RayEndpoints::Continuation(surface.PositionWorld, surface.GeometricNormalWorld, surface.PositionError, scatter.DirectionWorld);
			const bool bCrossesSurface = dot(scatter.DirectionWorld, surface.GeometricNormalWorld) < 0.0f;
			InteriorList interior = surface.Interior;
			if (bCrossesSurface)
			{
				interior = surface.InteriorBehind;
			}
			const SolidTransport::Segment segment = SolidTransport::TraceSegment(SceneTlas, ray, RayTracingInstanceMaskAll, interior);
			diffuseThroughput *= segment.Transmittance;
			specularThroughput *= segment.Transmittance;
			if (!segment.bFound)
			{
				const float3 skyRadiance = SampleSkyRadiance(SkyTexture, SecondSkyTexture, SamplerLinearNoMipWrapClampClamp, scatter.DirectionWorld);
				result.DiffuseContribution += diffuseThroughput * skyRadiance;
				result.SpecularContribution += specularThroughput * skyRadiance;
				result.SpecularHitDistance = bSpecularChain ? SkyHitDistance : result.SpecularHitDistance;
				break;
			}

			const RayTracingHitSurfaceData hit = segment.Hit;
			const bool bBlendedOverBackground = false;
			const PathSurface hitSurface = {
				hit.PositionWorld,
				hit.PositionError,
				hit.GeometricNormalWorld,
				segment.NormalWorld,
				-scatter.DirectionWorld,
				hit.Surface.Material,
				interior,
				segment.InteriorBehind,
				bBlendedOverBackground};
			const float3 emission = hit.Surface.Material.Opacity * hit.Surface.Emissive;
			const float3 hitRadiance = emission + SampleDirectLighting(hitSurface, seed, bounceIndex);
			result.DiffuseContribution += diffuseThroughput * hitRadiance;
			result.SpecularContribution += specularThroughput * hitRadiance;
			if (bSpecularChain)
			{
				result.SpecularHitDistance += segment.Distance;
			}
			// Like RTXPT, the distance runs on through smooth glass to what is seen in it.
			const bool bSmoothGlass = hitSurface.Material.bRefractive && hitSurface.Material.Roughness == 0.0f;
			bSpecularChain = bSpecularChain && bSmoothGlass;
			surface = hitSurface;
		}
		return result;
	}
}
