// Maps uniform random points to directions and positions with a known density.

#pragma once

#include "/Engine/Common/Constants.hlsli"
#include "/Engine/Common/Math.hlsli"

namespace CommonSampling
{
	float3 SphericalDirection(float cosTheta, float phi)
	{
		const float sinThetaSquared = saturate(1.0f - cosTheta * cosTheta);
		const float sinTheta = sqrt(sinThetaSquared);
		const float3 sphericalDirection = float3(cos(phi) * sinTheta, sin(phi) * sinTheta, cosTheta);
		return sphericalDirection;
	}

	// Uniform over the cone's solid angle, density 1 / (2 pi (1 - cosHalfAngle)) (PBRT-v4 A.5.4).
	float3 SampleConeDirection(float3 axis, float cosHalfAngle, float2 sample)
	{
		const float cosTheta = lerp(1.0f, cosHalfAngle, sample.x);
		const float3 localDirection = SphericalDirection(cosTheta, TWO_PI * sample.y);

		const float3x3 basis = BuildOrthonormalBasis(axis);
		const float3 direction = mul(localDirection, basis);
		const float3 coneDirection = normalize(direction);
		return coneDirection;
	}

	// Uniform over the disk's area (PBRT-v4 A.5.1, polar mapping).
	float3 SampleDiskPoint(float3 center, float3 normal, float radius, float2 sample)
	{
		const float phi = TWO_PI * sample.y;
		const float cosPhi = cos(phi);
		const float sinPhi = sin(phi);
		const float3 localPoint = float3(cosPhi, sinPhi, 0.0f) * (radius * sqrt(sample.x));

		const float3x3 basis = BuildOrthonormalBasis(normal);
		const float3 diskPoint = center + mul(localPoint, basis);
		return diskPoint;
	}

	// Density cosTheta / pi (PBRT-v4 A.5.3).
	float3 SampleCosineHemisphereDirection(float3 normal, float2 sample)
	{
		const float cosThetaSquared = saturate(1.0f - sample.y);
		const float cosTheta = sqrt(cosThetaSquared);
		const float3 localDirection = SphericalDirection(cosTheta, TWO_PI * sample.x);

		const float3x3 basis = BuildOrthonormalBasis(normal);
		const float3 direction = mul(localDirection, basis);
		const float3 cosineHemisphereDirection = normalize(direction);
		return cosineHemisphereDirection;
	}
}
