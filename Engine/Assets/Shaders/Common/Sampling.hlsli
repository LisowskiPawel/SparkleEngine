// Maps uniform random points to directions and positions with a known density.

#pragma once

#include "/Engine/Common/Constants.hlsli"
#include "/Engine/Common/Math.hlsli"

namespace CommonSampling
{
	float3 SphericalDirection(float cosTheta, float phi)
	{
		const float sinTheta = sqrt(saturate(1.0f - cosTheta * cosTheta));
		return float3(cos(phi) * sinTheta, sin(phi) * sinTheta, cosTheta);
	}

	// Uniform over the cone's solid angle, density 1 / (2 pi (1 - cosHalfAngle)) (PBRT-v4 A.5.4).
	float3 SampleConeDirection(float3 axis, float cosHalfAngle, float2 sample)
	{
		const float3 localDirection = SphericalDirection(lerp(1.0f, cosHalfAngle, sample.x), TWO_PI * sample.y);
		return normalize(mul(localDirection, BuildOrthonormalBasis(axis)));
	}

	// Uniform over the disk's area (PBRT-v4 A.5.1, polar mapping).
	float3 SampleDiskPoint(float3 center, float3 normal, float radius, float2 sample)
	{
		const float phi = TWO_PI * sample.y;
		const float3 localPoint = float3(cos(phi), sin(phi), 0.0f) * (radius * sqrt(sample.x));
		return center + mul(localPoint, BuildOrthonormalBasis(normal));
	}

	// Density cosTheta / pi (PBRT-v4 A.5.3).
	float3 SampleCosineHemisphereDirection(float3 normal, float2 sample)
	{
		const float3 localDirection = SphericalDirection(sqrt(saturate(1.0f - sample.y)), TWO_PI * sample.x);
		return normalize(mul(localDirection, BuildOrthonormalBasis(normal)));
	}
}
