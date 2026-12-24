#pragma once

#include "/Engine/Common/Constants.hlsli"
#include "/Engine/Common/Math.hlsli"

namespace CommonSampling
{
	// Rows are tangent, bitangent and normal, so mul(local, basis) rotates a local vector into the frame.
	float3x3 BuildOrthonormalBasis(float3 normal)
	{
		const float3 axis = SafeNormalize(normal);
		const float signValue = axis.z >= 0.0f ? 1.0f : -1.0f;
		const float basisA = -1.0f / (signValue + axis.z);
		const float basisB = axis.x * axis.y * basisA;

		const float3 tangent = float3(1.0f + signValue * axis.x * axis.x * basisA, signValue * basisB, -signValue * axis.x);
		const float3 bitangent = float3(basisB, signValue + axis.y * axis.y * basisA, -axis.y);
		return float3x3(tangent, bitangent, axis);
	}

	float3 SphericalDirection(float cosTheta, float phi)
	{
		const float sinTheta = sqrt(saturate(1.0f - cosTheta * cosTheta));
		return float3(cos(phi) * sinTheta, sin(phi) * sinTheta, cosTheta);
	}

	float3 SampleConeDirection(float3 axis, float cosHalfAngle, float2 sample)
	{
		const float3 localDirection = SphericalDirection(lerp(1.0f, cosHalfAngle, sample.x), TWO_PI * sample.y);
		return normalize(mul(localDirection, BuildOrthonormalBasis(axis)));
	}

	float3 SampleSphereDirection(float3 axis, float2 sample)
	{
		const float3 localDirection = SphericalDirection(1.0f - 2.0f * sample.x, TWO_PI * sample.y);
		return normalize(mul(localDirection, BuildOrthonormalBasis(axis)));
	}

	float3 SampleDiskPoint(float3 center, float3 normal, float radius, float2 sample)
	{
		const float phi = TWO_PI * sample.y;
		const float3 localPoint = float3(cos(phi), sin(phi), 0.0f) * (radius * sqrt(sample.x));
		return center + mul(localPoint, BuildOrthonormalBasis(normal));
	}

	float3 SampleCosineHemisphereDirection(float3 normal, float2 sample)
	{
		const float3 localDirection = SphericalDirection(sqrt(saturate(1.0f - sample.y)), TWO_PI * sample.x);
		return normalize(mul(localDirection, BuildOrthonormalBasis(normal)));
	}
}
