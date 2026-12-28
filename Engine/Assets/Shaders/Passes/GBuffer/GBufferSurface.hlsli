// The shaded surface a pixel sees, rebuilt from the G-buffer and scene depth.

#pragma once

#include "/Engine/Geometry/ScreenSpace.hlsli"
#include "/Engine/Geometry/TangentFrame.hlsli"
#include "/Engine/Material/SurfaceMaterial.hlsli"
#include "/Engine/Passes/GBuffer/GBufferDirections.hlsli"
#include "/Engine/Passes/GBuffer/SceneDepthEncoding.hlsli"

Texture2D GBufferBaseColor;
Texture2D GBufferWorldPixelNormal;
Texture2D GBufferWorldVertexNormal;
Texture2D GBufferMaterial;
Texture2D GBufferSubsurface;
Texture2D SceneDepth;

struct GBufferSurface
{
	SurfaceMaterial Material;
	float3 WorldPixelNormal;
	float3 WorldVertexNormal;
	float3 WorldGeometricNormal;
	float3 PositionWorld;
	float3 ViewDirectionWorld;
	float ViewDistance;
	bool bValid;
};

float LoadSceneDepth(uint2 pixelCoord)
{
	const float sceneDepth = SceneDepth.Load(int3(pixelCoord, 0)).r;
	return sceneDepth;
}

float3 ReconstructGBufferWorldPosition(uint2 pixelCoord, float sceneDepth)
{
	const float3 positionView = PixelToViewPosition(pixelCoord, sceneDepth, CurrentJitterNdc);
	const float3 reconstructGBufferWorldPosition = mul(float4(positionView, 1.0f), InvViewMTX).xyz;
	return reconstructGBufferWorldPosition;
}

SurfaceMaterial DecodeGBufferMaterial(float4 baseColor, float4 normalRoughness, float4 materialSample, float4 subsurface)
{
	SurfaceMaterial material;
	material.BaseColor = baseColor.rgb;
	material.Metallic = materialSample.r;
	material.Roughness = normalRoughness.a;
	material.SetDielectricF0(materialSample.b);
	material.SubsurfaceColor = subsurface.rgb;
	material.SubsurfaceStrength = subsurface.a;

	// The G-buffer stores no blended surface and no thin glass, so what transmits is the outside of a solid.
	material.Opacity = 1.0f;
	material.Transmission = baseColor.a;
	material.bRefractive = material.Transmission > 0.0f;
	return material;
}

GBufferSurface BuildGBufferSurface(SurfaceMaterial material, float3 worldPixelNormal, float4 encodedNormals, float3 positionWorld, float3 rayOriginWorld)
{
	const float3 surfaceToViewer = rayOriginWorld - positionWorld;
	GBufferSurface surface = (GBufferSurface) 0;
	surface.Material = material;
	surface.PositionWorld = positionWorld;
	surface.ViewDistance = length(surfaceToViewer);
	surface.ViewDirectionWorld = surfaceToViewer / surface.ViewDistance;

	const float3 unitNormal = SafeNormalize(worldPixelNormal);
	surface.WorldPixelNormal = FaceShadingNormalToViewer(unitNormal, surface.ViewDirectionWorld);
	surface.WorldVertexNormal = GBufferDirections::Decode(encodedNormals.xy);
	surface.WorldGeometricNormal = GBufferDirections::Decode(encodedNormals.zw);
	surface.bValid = true;
	return surface;
}

// Bound on the error of a position from the depth buffer, along the normal, for the start of a ray. It is far coarser than a
// traced hit point, so it takes the magnitudes of Waechter and Binder 2019, "A Fast and Robust Method for Avoiding
// Self-Intersection" (Ray Tracing Gems, chapter 6): 2^-16 near the origin, growing with the coordinate along the normal. The
// rasterizer also moves vertices to a grid of 1/256 pixel (Direct3D 11.3 functional specification, section 3.4.1).
float GBufferPositionError(float3 positionWorld, float3 worldGeometricNormal)
{
	const float3 normalMagnitude = abs(worldGeometricNormal);
	const float3 positionMagnitude = abs(positionWorld);
	const float projectedMagnitude = dot(normalMagnitude, positionMagnitude);
	const float depthError = 0x1.0p-16f * max(1.0f, projectedMagnitude);
	const float gBufferPositionError = depthError + ComputePixelSizeWorld(positionWorld) / 256.0f;
	return gBufferPositionError;
}

GBufferSurface LoadGBufferSurface(uint2 pixelCoord)
{
	const float sceneDepth = LoadSceneDepth(pixelCoord);
	const bool bIsSkyDepth = SceneDepthEncoding::IsSkyDepth(sceneDepth, FarZ);
	if (bIsSkyDepth)
	{
		const GBufferSurface gBufferSurface = (GBufferSurface) 0;
		return gBufferSurface;
	}

	const int3 pixel = int3(pixelCoord, 0);
	const float4 normalRoughness = GBufferWorldPixelNormal.Load(pixel);
	const float4 encodedNormals = GBufferWorldVertexNormal.Load(pixel);
	const float4 materialSample = GBufferMaterial.Load(pixel);
	const float4 baseColor = GBufferBaseColor.Load(pixel);
	const float4 subsurface = GBufferSubsurface.Load(pixel);

	const SurfaceMaterial material = DecodeGBufferMaterial(baseColor, normalRoughness, materialSample, subsurface);
	const float3 positionWorld = ReconstructGBufferWorldPosition(pixelCoord, sceneDepth);
	const float3 rayOriginWorld = ComputePixelRayOriginWorld(pixelCoord);
	const GBufferSurface resolvedGBufferSurface = BuildGBufferSurface(material, normalRoughness.xyz, encodedNormals, positionWorld, rayOriginWorld);
	return resolvedGBufferSurface;
}
