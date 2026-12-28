// Vector operations any shader may need: safe normalisation and orthonormal frames.

#pragma once

float3 SafeNormalize(float3 v)
{
	const float len = length(v);
	const float3 safeNormalize = len > 1.0e-6f ? v / len : float3(0.0f, 0.0f, 1.0f);
	return safeNormalize;
}

// Rows are tangent, bitangent and normal, so mul(local, basis) rotates a local vector into the frame
// (Duff et al. 2017, "Building an Orthonormal Basis, Revisited", JCGT 6(1)).
float3x3 BuildOrthonormalBasis(float3 basisAxis)
{
	const float3 axis = SafeNormalize(basisAxis);
	const float signValue = axis.z >= 0.0f ? 1.0f : -1.0f;
	const float basisA = -1.0f / (signValue + axis.z);
	const float basisB = axis.x * axis.y * basisA;

	const float3 tangent = float3(1.0f + signValue * axis.x * axis.x * basisA, signValue * basisB, -signValue * axis.x);
	const float3 bitangent = float3(basisB, signValue + axis.y * axis.y * basisA, -axis.y);
	const float3x3 orthonormalBasis = float3x3(tangent, bitangent, axis);
	return orthonormalBasis;
}
