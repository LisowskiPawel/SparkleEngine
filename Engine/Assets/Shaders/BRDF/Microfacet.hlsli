// The GGX microfacet reflection lobe: its normal distribution, Smith masking-shadowing and visible-normal sampling.

#pragma once

#include "/Engine/Common/Constants.hlsli"

// Directions are unit length and point away from the surface. Alpha is the glTF perceptual roughness squared
// (glTF 2.0 appendix B.3.2).
namespace Microfacet
{
	// Trowbridge-Reitz density (PBRT-v4 9.6.1). sin^2 comes from |N x H|^2, which stays exact as H approaches N
	// (Filament, "Physically Based Rendering in Filament" 4.4.1). A mirror has no density.
	float Distribution(float3 worldPixelNormal, float3 worldHalfVector, float alpha)
	{
		const bool bSmoothSurface = alpha == 0.0f;
		if (bSmoothSurface)
		{
			return 0.0f;
		}

		const float normalDotHalf = dot(worldPixelNormal, worldHalfVector);
		const float NoH = saturate(normalDotHalf);
		const float3 crossNormalHalf = cross(worldPixelNormal, worldHalfVector);
		const float sinTheta2 = dot(crossNormalHalf, crossNormalHalf);
		const float ratio = alpha / (sinTheta2 + alpha * alpha * NoH * NoH);
		const float distribution = ratio * ratio * INV_PI;
		return distribution;
	}

	// Smith masking of one direction, G1 = 1 / (1 + Lambda) (Heitz 2014, "Understanding the Masking-Shadowing
	// Function in Microfacet-Based BRDFs", GGX Lambda; PBRT-v4 9.6.2).
	float Masking(float NoX, float alpha)
	{
		const float NoX2 = NoX * NoX;
		const float tanTheta2 = (1.0f - NoX2) / NoX2;
		const float masking = 2.0f / (1.0f + sqrt(1.0f + alpha * alpha * tanTheta2));
		return masking;
	}

	// Height-correlated masking-shadowing over 4 NoL NoV (Heitz 2014; PBRT-v4 9.6.3), in the form of Lagarde and
	// de Rousiers 2014, "Moving Frostbite to Physically Based Rendering", V_SmithGGXCorrelated.
	float Visibility(float NoV, float NoL, float alpha)
	{
		const float alpha2 = alpha * alpha;
		const float lambdaV = NoL * sqrt(NoV * NoV * (1.0f - alpha2) + alpha2);
		const float lambdaL = NoV * sqrt(NoL * NoL * (1.0f - alpha2) + alpha2);
		const float visibility = 0.5f / max(lambdaV + lambdaL, 1.0e-6f);
		return visibility;
	}

	// Half vector drawn from the normals visible along the view direction, in the frame whose Z axis is the pixel normal
	// (Heitz 2018, "Sampling the GGX Distribution of Visible Normals", JCGT 7(4), listing 1).
	float3 SampleVisibleTangentFacetNormal(float3 tangentViewDirection, float alpha, float2 sample)
	{
		const float3 stretchedView = normalize(float3(alpha * tangentViewDirection.xy, tangentViewDirection.z));
		const float length2 = dot(stretchedView.xy, stretchedView.xy);
		const float3 basis1 = length2 > 0.0f ? float3(-stretchedView.y, stretchedView.x, 0.0f) * rsqrt(length2) : float3(1.0f, 0.0f, 0.0f);
		const float3 basis2 = cross(stretchedView, basis1);

		const float radius = sqrt(sample.x);
		const float phi = TWO_PI * sample.y;
		const float diskX = radius * cos(phi);
		const float blend = 0.5f * (1.0f + stretchedView.z);
		const float diskHeightSquared = max(0.0f, 1.0f - diskX * diskX);
		const float diskHeight = sqrt(diskHeightSquared);
		const float diskY = lerp(diskHeight, radius * sin(phi), blend);

		const float projectedZSquared = max(0.0f, 1.0f - diskX * diskX - diskY * diskY);
		const float projectedZ = sqrt(projectedZSquared);
		const float3 stretchedTangentFacetNormal = diskX * basis1 + diskY * basis2 + projectedZ * stretchedView;
		const float visibleZ = max(stretchedTangentFacetNormal.z, 0.0f);
		const float3 tangentFacetNormal = normalize(float3(alpha * stretchedTangentFacetNormal.xy, visibleZ));
		return tangentFacetNormal;
	}

	// Solid-angle density of the direction that mirrors the view about a sampled visible facet normal:
	// D_v(H) / (4 VoH) = D(H) G1(V) / (4 NoV) (Heitz 2018, section 2; PBRT-v4 9.6.4 and 9.6.5).
	float VisibleNormalReflectionPdf(float3 worldPixelNormal, float3 worldHalfVector, float NoV, float alpha)
	{
		const float visibleNormalReflectionPdf = Distribution(worldPixelNormal, worldHalfVector, alpha) * Masking(NoV, alpha) / (4.0f * NoV);
		return visibleNormalReflectionPdf;
	}
}
