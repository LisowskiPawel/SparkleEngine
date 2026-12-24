#pragma once

#include "/Engine/Common/Sampling.hlsli"

float3 OrthonormalizeTangent(float3 tangent, float3 normal)
{
	const float3 projectedTangent = tangent - normal * dot(tangent, normal);
	const float lengthSquared = dot(projectedTangent, projectedTangent);
	return lengthSquared > 0.0f ? projectedTangent * rsqrt(lengthSquared) : CommonSampling::BuildOrthonormalBasis(normal)[0];
}

float3 TransformTangentNormalToWorld(float3 normalTangent, float3 normalWorld, float3 tangentWorld, float tangentSign)
{
	const float3 bitangentWorld = cross(normalWorld, tangentWorld) * (tangentSign >= 0.0f ? 1.0f : -1.0f);
	return normalize(mul(normalTangent, float3x3(tangentWorld, bitangentWorld, normalWorld)));
}
