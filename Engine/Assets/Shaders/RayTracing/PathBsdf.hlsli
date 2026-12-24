#pragma once

#include "/Engine/Common/Constants.hlsli"
#include "/Engine/BRDF/Diffuse.hlsli"
#include "/Engine/BRDF/Fresnel.hlsli"
#include "/Engine/BRDF/Distribution.hlsli"
#include "/Engine/Common/Sampling.hlsli"
#include "/Engine/RayTracing/PathSurface.hlsli"

namespace PathBsdf
{
	struct DirectionSample
	{
		float3 DirectionWorld;
		float3 DiffuseThroughput;
		float3 SpecularThroughput;
		bool bHasSupport;
	};

	float SmithG1(float noX, float alpha)
	{
		const float noX2 = noX * noX;
		const float tanTheta2 = (1.0f - noX2) / noX2;
		return 2.0f / (1.0f + sqrt(1.0f + alpha * alpha * tanTheta2));
	}

	float ShadingNormalCorrection(RayTracingPathSurface surface, float3 directionWorld)
	{
		const float wiNs = dot(directionWorld, surface.NormalWorld);
		const float woNg = dot(surface.ViewDirWorld, surface.GeometricNormalWorld);
		const float wiNg = dot(directionWorld, surface.GeometricNormalWorld);
		const float woNs = dot(surface.ViewDirWorld, surface.NormalWorld);
		const float denominator = wiNg * woNs;
		return denominator != 0.0f ? abs((wiNs * woNg) / denominator) : 0.0f;
	}

	DirectionSample SampleContinuous(RayTracingPathSurface surface, float3 directionWorld, float diffuseMass, bool bEvaluateDiffuse, bool bEvaluateSpecular)
	{
		DirectionSample result = (DirectionSample) 0;
		result.DirectionWorld = directionWorld;
		const float noL = dot(surface.NormalWorld, directionWorld);
		const float noV = dot(surface.NormalWorld, surface.ViewDirWorld);
		const float ngL = dot(surface.GeometricNormalWorld, directionWorld);
		if (min(noL, noV) <= 0.0f || ngL <= 0.0f)
		{
			return result;
		}

		// Both directions lie above the shading plane, so their half vector is well defined and faces the normal.
		const float3 halfVector = normalize(directionWorld + surface.ViewDirWorld);
		const float3 fresnel = BRDF::Fresnel::Schlick(dot(surface.ViewDirWorld, halfVector), surface.Material.SpecularF0());
		const float3 diffuse = (1.0f - fresnel) * BRDF::Diffuse::Lambert(surface.Material.DiffuseAlbedo());

		// A mirror lobe has no density for directions chosen by the diffuse lobe; its distribution evaluates to zero.
		const float alpha = surface.Material.Roughness * surface.Material.Roughness;
		const float visibleDistribution = BRDF::Distribution::GGX(surface.NormalWorld, halfVector, alpha) * SmithG1(noV, alpha) / (4.0f * noV);
		const float3 specular = fresnel * visibleDistribution * SmithG1(noL, alpha) / noL;

		const float pdfW = diffuseMass * noL * INV_PI + (1.0f - diffuseMass) * visibleDistribution;
		if (pdfW > 0.0f)
		{
			const float sampleWeight = ShadingNormalCorrection(surface, directionWorld) * ngL / pdfW;
			result.DiffuseThroughput = bEvaluateDiffuse ? diffuse * sampleWeight : 0.0f.xxx;
			result.SpecularThroughput = bEvaluateSpecular ? specular * sampleWeight : 0.0f.xxx;
			result.bHasSupport = any(result.DiffuseThroughput + result.SpecularThroughput > 0.0f);
		}
		return result;
	}

	// Visible-normal sampling, Heitz 2018 (JCGT 7.4).
	float3 SampleGGXReflection(RayTracingPathSurface surface, float2 sample)
	{
		const float3x3 basis = CommonSampling::BuildOrthonormalBasis(surface.NormalWorld);
		const float alpha = surface.Material.Roughness * surface.Material.Roughness;
		const float3 localView = mul(basis, surface.ViewDirWorld);
		const float3 stretchedView = normalize(float3(alpha * localView.xy, localView.z));

		const float length2 = dot(stretchedView.xy, stretchedView.xy);
		const float3 basis1 = length2 > 0.0f ? float3(-stretchedView.y, stretchedView.x, 0.0f) * rsqrt(length2) : float3(1.0f, 0.0f, 0.0f);
		const float3 basis2 = cross(stretchedView, basis1);

		const float radius = sqrt(sample.x);
		const float phi = TWO_PI * sample.y;
		const float diskX = radius * cos(phi);
		const float blend = 0.5f * (1.0f + stretchedView.z);
		const float diskY = lerp(sqrt(max(0.0f, 1.0f - diskX * diskX)), radius * sin(phi), blend);
		const float projectedZ = sqrt(max(0.0f, 1.0f - diskX * diskX - diskY * diskY));
		const float3 visibleNormal = diskX * basis1 + diskY * basis2 + projectedZ * stretchedView;

		const float3 localHalfVector = float3(alpha * visibleNormal.xy, max(visibleNormal.z, 0.0f));
		return normalize(reflect(-surface.ViewDirWorld, normalize(mul(localHalfVector, basis))));
	}

	DirectionSample SampleMirror(RayTracingPathSurface surface, float specularMass, bool bEvaluateSpecular)
	{
		DirectionSample result = (DirectionSample) 0;
		result.DirectionWorld = reflect(-surface.ViewDirWorld, surface.NormalWorld);
		const float noV = dot(surface.ViewDirWorld, surface.NormalWorld);
		const float ngV = dot(surface.ViewDirWorld, surface.GeometricNormalWorld);
		const float ngL = dot(result.DirectionWorld, surface.GeometricNormalWorld);
		const bool bAboveSurface = min(noV, ngV) > 0.0f && ngL > 0.0f;
		if (bEvaluateSpecular && bAboveSurface)
		{
			const float3 fresnel = BRDF::Fresnel::Schlick(noV, surface.Material.SpecularF0());
			result.SpecularThroughput = fresnel * ShadingNormalCorrection(surface, result.DirectionWorld) / specularMass;
			result.bHasSupport = any(result.SpecularThroughput > 0.0f);
		}
		return result;
	}

	DirectionSample Sample(RayTracingPathSurface surface, float diffuseMass, float lobeSample, float2 directionSample, bool bEvaluateDiffuse, bool bEvaluateSpecular)
	{
		const bool bSampleDiffuse = lobeSample < diffuseMass;
		if (!bSampleDiffuse && surface.Material.Roughness == 0.0f)
		{
			return SampleMirror(surface, 1.0f - diffuseMass, bEvaluateSpecular);
		}

		float3 directionWorld;
		if (bSampleDiffuse)
		{
			directionWorld = CommonSampling::SampleCosineHemisphereDirection(surface.NormalWorld, directionSample);
		}
		else
		{
			directionWorld = SampleGGXReflection(surface, directionSample);
		}
		return SampleContinuous(surface, directionWorld, diffuseMass, bEvaluateDiffuse, bEvaluateSpecular);
	}
}
