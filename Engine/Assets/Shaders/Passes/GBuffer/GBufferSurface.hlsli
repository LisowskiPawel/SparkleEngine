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
	float3 WorldTriangleNormal;
	float3 WorldPosition;
	float3 WorldViewDirection;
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
	const float3 viewPosition = PixelToViewPosition(pixelCoord, sceneDepth, CurrentNdcJitter);
	const float3 worldPosition = mul(float4(viewPosition, 1.0f), ViewToWorldMatrix).xyz;
	return worldPosition;
}

float3 DecodeGBufferWorldPixelNormal(float4 worldPixelNormalRoughness, float3 worldViewDirection)
{
	const float3 worldPixelNormal = SafeNormalize(worldPixelNormalRoughness.xyz);
	return FaceWorldPixelNormalToViewer(worldPixelNormal, worldViewDirection);
}

SurfaceMaterial DecodeGBufferMaterial(float4 baseColor, float4 worldPixelNormalRoughness, float4 materialSample, float4 subsurface)
{
	SurfaceMaterial material;
	material.BaseColor = baseColor.rgb;
	material.Metallic = materialSample.r;
	material.Roughness = worldPixelNormalRoughness.a;
	material.SetDielectricF0(materialSample.b);
	material.SubsurfaceColor = subsurface.rgb;
	material.SubsurfaceStrength = subsurface.a;

	// The G-buffer stores no blended surface and no thin glass, so what transmits is the outside of a solid.
	material.Opacity = 1.0f;
	material.Transmission = baseColor.a;
	material.bRefractive = material.Transmission > 0.0f;
	return material;
}

// Current and previous surfaces share one layout. Only the camera reconstruction differs (RTXDI RAB_Surface).
GBufferSurface LoadSurfaceAt(
	uint2 pixelCoord,
	float3 worldPosition,
	float3 worldRayOrigin,
	Texture2D baseColorTexture,
	Texture2D worldPixelNormalTexture,
	Texture2D worldVertexNormalTexture,
	Texture2D materialTexture,
	Texture2D subsurfaceTexture)
{
	const int3 pixel = int3(pixelCoord, 0);
	const float4 baseColor = baseColorTexture.Load(pixel);
	const float4 worldPixelNormalRoughness = worldPixelNormalTexture.Load(pixel);
	const float4 encodedWorldNormals = worldVertexNormalTexture.Load(pixel);
	const float4 materialSample = materialTexture.Load(pixel);
	const float4 subsurface = subsurfaceTexture.Load(pixel);

	const float3 surfaceToViewer = worldRayOrigin - worldPosition;
	GBufferSurface surface;
	surface.Material = DecodeGBufferMaterial(baseColor, worldPixelNormalRoughness, materialSample, subsurface);
	surface.WorldPosition = worldPosition;
	surface.ViewDistance = length(surfaceToViewer);
	surface.WorldViewDirection = surfaceToViewer / surface.ViewDistance;

	surface.WorldPixelNormal = DecodeGBufferWorldPixelNormal(worldPixelNormalRoughness, surface.WorldViewDirection);
	surface.WorldVertexNormal = GBufferDirections::UnpackWorldVertexNormal(encodedWorldNormals);
	surface.WorldTriangleNormal = GBufferDirections::UnpackWorldTriangleNormal(encodedWorldNormals);
	surface.bValid = true;
	return surface;
}

// Bound on the error of a position from the depth buffer, along the normal, for the start of a ray. It is far coarser than a
// traced hit point, so it takes the magnitudes of Waechter and Binder 2019, "A Fast and Robust Method for Avoiding
// Self-Intersection" (Ray Tracing Gems, chapter 6): 2^-16 near the origin, growing with the coordinate along the normal. The
// rasterizer also moves vertices to a grid of 1/256 pixel (Direct3D 11.3 functional specification, section 3.4.1).
float GBufferWorldPositionError(float3 worldPosition, float3 worldTriangleNormal)
{
	const float3 worldTriangleNormalMagnitude = abs(worldTriangleNormal);
	const float3 worldPositionMagnitude = abs(worldPosition);
	const float projectedMagnitude = dot(worldTriangleNormalMagnitude, worldPositionMagnitude);
	const float depthError = 0x1.0p-16f * max(1.0f, projectedMagnitude);
	const float worldPositionError = depthError + ComputeWorldPixelSize(worldPosition) / 256.0f;
	return worldPositionError;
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

	const float3 worldPosition = ReconstructGBufferWorldPosition(pixelCoord, sceneDepth);
	const float3 worldRayOrigin = ComputeWorldPixelRayOrigin(pixelCoord);
	return LoadSurfaceAt(pixelCoord, worldPosition, worldRayOrigin, GBufferBaseColor, GBufferWorldPixelNormal, GBufferWorldVertexNormal, GBufferMaterial, GBufferSubsurface);
}
