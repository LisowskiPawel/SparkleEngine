// The shading frame of a surface point: how a tangent-space normal becomes a world-space one that shading can use.

#pragma once

#include "/Engine/Common/Math.hlsli"
#include "/Engine/Resources/MeshInstanceShaderData.hlsli"

float3 OrthonormalizeTangent(float3 tangent, float3 normal)
{
	const float3 projectedTangent = tangent - normal * dot(tangent, normal);
	const float lengthSquared = dot(projectedTangent, projectedTangent);
	const float3 orthonormalizeTangent = lengthSquared > 0.0f ? projectedTangent * rsqrt(lengthSquared) : BuildOrthonormalBasis(normal)[0];
	return orthonormalizeTangent;
}

// A mirroring world matrix turns the cross product of normal and tangent around, and the handedness turns with it.
float TransformTangentSign(float tangentSign, MeshInstanceData mesh)
{
	const float transformTangentSign = (mesh.Flags & MeshInstanceFlag_Mirrored) != 0u ? -tangentSign : tangentSign;
	return transformTangentSign;
}

struct SurfaceFrame
{
	float3 WorldGeometricNormal;
	float3 WorldVertexNormal;
	float3 WorldPixelNormal;
	float3 WorldTangent;
};

// Align the interpolated normal to the triangle before applying the normal map (vk_gltf_renderer, get_hit.h.slang).
// A glTF double-sided back face reverses the complete frame after mapping.
SurfaceFrame BuildSurfaceFrame(float3 geometricNormal, float3 interpolatedNormal, float4 tangent, float3 normalTangent, float faceSign)
{
	const float lengthSquared = dot(interpolatedNormal, interpolatedNormal);
	const float3 unitNormal = lengthSquared > 0.0f ? interpolatedNormal * rsqrt(lengthSquared) : geometricNormal;
	const float3 vertexNormal = dot(unitNormal, geometricNormal) < 0.0f ? -unitNormal : unitNormal;

	const float3 worldTangent = OrthonormalizeTangent(tangent.xyz, vertexNormal);
	const float3 bitangent = cross(vertexNormal, worldTangent) * (tangent.w >= 0.0f ? 1.0f : -1.0f);
	const float3 mappedNormal = mul(normalTangent, float3x3(worldTangent, bitangent, vertexNormal));

	SurfaceFrame frame;
	frame.WorldGeometricNormal = faceSign * geometricNormal;
	frame.WorldVertexNormal = faceSign * vertexNormal;
	frame.WorldPixelNormal = faceSign * normalize(mappedNormal);
	frame.WorldTangent = faceSign * worldTangent;
	return frame;
}

// A visible surface can carry a shading normal that faces away from the viewer: the rim facet of coarsely tessellated
// smooth geometry, or a steep normal map seen at a grazing angle. The BSDF has no support there and the pixel turns
// black, so the normal is shifted toward the viewer by the part that faces away (Unity's Standard BRDF,
// UNITY_HANDLE_CORRECTLY_NEGATIVE_NDOTV).
float3 FaceShadingNormalToViewer(float3 normalWorld, float3 viewDirectionWorld)
{
	const float minimumViewCosine = 1.0e-4f;
	const float backFacing = minimumViewCosine - dot(normalWorld, viewDirectionWorld);
	const float3 faceShadingNormalToViewer = backFacing > 0.0f ? normalize(normalWorld + viewDirectionWorld * backFacing) : normalWorld;
	return faceShadingNormalToViewer;
}
