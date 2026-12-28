// The shading frame of a surface point: how a tangent-space normal becomes a world-space one that shading can use.

#pragma once

#include "/Engine/Common/Math.hlsli"
#include "/Engine/Resources/MeshInstanceShaderData.hlsli"

float3 OrthonormalizeTangent(float3 tangent, float3 normal)
{
	const float3 projectedTangent = tangent - normal * dot(tangent, normal);
	const float lengthSquared = dot(projectedTangent, projectedTangent);
	return lengthSquared > 0.0f ? projectedTangent * rsqrt(lengthSquared) : BuildOrthonormalBasis(normal)[0];
}

// Some meshes carry vertex normals that point behind their triangle. Turned over they shade the side that is seen
// (vk_gltf_renderer, get_hit.h.slang, does the same).
float3 AlignToGeometricNormal(float3 vertexNormal, float3 geometricNormal)
{
	return dot(vertexNormal, geometricNormal) < 0.0f ? -vertexNormal : vertexNormal;
}

// A mirroring world matrix turns the cross product of normal and tangent around, and the handedness turns with it.
float TransformTangentSign(float tangentSign, MeshInstanceData mesh)
{
	return (mesh.Flags & MeshInstanceFlag_Mirrored) != 0u ? -tangentSign : tangentSign;
}

// The bitangent is cross(normal, tangent) scaled by the tangent's handedness (glTF 2.0 section 3.7.2.1).
float3 TransformTangentNormalToWorld(float3 normalTangent, float3 normalWorld, float3 tangentWorld, float tangentSign)
{
	const float3 bitangentWorld = cross(normalWorld, tangentWorld) * (tangentSign >= 0.0f ? 1.0f : -1.0f);
	return normalize(mul(normalTangent, float3x3(tangentWorld, bitangentWorld, normalWorld)));
}

// A visible surface can carry a shading normal that faces away from the viewer: the rim facet of coarsely tessellated
// smooth geometry, or a steep normal map seen at a grazing angle. The BSDF has no support there and the pixel turns
// black, so the normal is shifted toward the viewer by the part that faces away (Unity's Standard BRDF,
// UNITY_HANDLE_CORRECTLY_NEGATIVE_NDOTV). Falcor's adjustShadingNormal needs the geometric normal, which not every
// caller has.
float3 FaceShadingNormalToViewer(float3 normalWorld, float3 viewDirectionWorld)
{
	const float minimumViewCosine = 1.0e-4f;
	const float backFacing = minimumViewCosine - dot(normalWorld, viewDirectionWorld);
	return backFacing > 0.0f ? normalize(normalWorld + viewDirectionWorld * backFacing) : normalWorld;
}
