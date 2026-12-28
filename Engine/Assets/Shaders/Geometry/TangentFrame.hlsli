// The shading frame of a surface point: how a tangent-space normal becomes a world-space one that shading can use.

#pragma once

#include "/Engine/Common/Math.hlsli"
#include "/Engine/Resources/MeshInstanceShaderData.hlsli"

// Keep the frame linear until interpolation. A mirrored instance reverses the tangent handedness.
void TransformVertexFrame(MeshInstanceData mesh, float3 objectVertexNormal, float4 objectTangent, out float3 worldVertexNormal, out float4 worldTangent)
{
	worldVertexNormal = mul((float3x3) mesh.WorldToObjectMatrix, objectVertexNormal);
	const float3 worldAxis = mul(objectTangent.xyz, (float3x3) mesh.ObjectToWorldMatrix);
	const bool bMirrored = (mesh.Flags & MeshInstanceFlag_Mirrored) != 0u;
	worldTangent = float4(worldAxis, bMirrored ? -objectTangent.w : objectTangent.w);
}

float3 OrthonormalizeWorldTangent(float3 worldTangent, float3 worldVertexNormal)
{
	const float3 projected = worldTangent - worldVertexNormal * dot(worldTangent, worldVertexNormal);
	const float lengthSquared = dot(projected, projected);
	const float3 unitWorldTangent = lengthSquared > 0.0f ? projected * rsqrt(lengthSquared) : BuildOrthonormalBasis(worldVertexNormal)[0];
	return unitWorldTangent;
}

struct SurfaceFrame
{
	float3 WorldTriangleNormal;
	float3 WorldVertexNormal;
	float3 WorldPixelNormal;
	float3 WorldTangent;
};

// Align the interpolated normal to the triangle before applying the normal map (vk_gltf_renderer, get_hit.h.slang).
// A glTF double-sided back face reverses the complete frame after mapping.
SurfaceFrame BuildSurfaceFrame(float3 worldTriangleNormal, float3 interpolatedWorldVertexNormal, float4 interpolatedWorldTangent, float3 tangentPixelNormal, float faceSign)
{
	const float lengthSquared = dot(interpolatedWorldVertexNormal, interpolatedWorldVertexNormal);
	const float3 unitWorldVertexNormal = lengthSquared > 0.0f ? interpolatedWorldVertexNormal * rsqrt(lengthSquared) : worldTriangleNormal;
	const float3 worldVertexNormal = dot(unitWorldVertexNormal, worldTriangleNormal) < 0.0f ? -unitWorldVertexNormal : unitWorldVertexNormal;

	const float3 worldTangent = OrthonormalizeWorldTangent(interpolatedWorldTangent.xyz, worldVertexNormal);
	const float3 worldBitangent = cross(worldVertexNormal, worldTangent) * (interpolatedWorldTangent.w >= 0.0f ? 1.0f : -1.0f);
	const float3 worldPixelNormal = mul(tangentPixelNormal, float3x3(worldTangent, worldBitangent, worldVertexNormal));

	SurfaceFrame frame;
	frame.WorldTriangleNormal = faceSign * worldTriangleNormal;
	frame.WorldVertexNormal = faceSign * worldVertexNormal;
	frame.WorldPixelNormal = faceSign * normalize(worldPixelNormal);
	frame.WorldTangent = faceSign * worldTangent;
	return frame;
}

// A visible surface can carry a shading normal that faces away from the viewer: the rim facet of coarsely tessellated
// smooth geometry, or a steep normal map seen at a grazing angle. The BSDF has no support there and the pixel turns
// black, so the normal is shifted toward the viewer by the part that faces away (Unity's Standard BRDF,
// UNITY_HANDLE_CORRECTLY_NEGATIVE_NDOTV).
float3 FaceWorldPixelNormalToViewer(float3 worldPixelNormal, float3 worldViewDirection)
{
	const float minimumViewCosine = 1.0e-4f;
	const float backFacing = minimumViewCosine - dot(worldPixelNormal, worldViewDirection);
	const float3 facingWorldPixelNormal = backFacing > 0.0f ? normalize(worldPixelNormal + worldViewDirection * backFacing) : worldPixelNormal;
	return facingWorldPixelNormal;
}
