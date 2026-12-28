// The shaded surface a pixel sees, rebuilt from the G-buffer and scene depth.

#pragma once

#include "/Engine/BRDF/DielectricInterface.hlsli"
#include "/Engine/Geometry/ScreenSpace.hlsli"
#include "/Engine/Geometry/TangentFrame.hlsli"
#include "/Engine/Material/SurfaceMaterial.hlsli"
#include "/Engine/Passes/GBuffer/SceneDepthEncoding.hlsli"

Texture2D GBufferBaseColor;
Texture2D GBufferWorldNormal;
Texture2D GBufferMaterial;
Texture2D GBufferSubsurface;
Texture2D SceneDepth;

struct GBufferSurface
{
	SurfaceMaterial Material;
	float3 NormalWorld;
	float3 PositionWorld;
	float3 ViewDirectionWorld;
	float ViewDistance;
	// Set only by passes that trace paths, which need more of a solid's material than the G-buffer stores.
	uint MaterialSlot;
	bool bValid;
};

float LoadSceneDepth(uint2 pixelCoord)
{
	return SceneDepth.Load(int3(pixelCoord, 0)).r;
}

float3 LoadGBufferNormal(uint2 pixelCoord)
{
	return SafeNormalize(GBufferWorldNormal.Load(int3(pixelCoord, 0)).xyz);
}

float3 ReconstructGBufferWorldPosition(uint2 pixelCoord, float sceneDepth)
{
	const float3 positionView = PixelToViewPosition(pixelCoord, sceneDepth, CurrentJitterNdc);
	return mul(float4(positionView, 1.0f), InvViewMTX).xyz;
}

SurfaceMaterial DecodeGBufferMaterial(float4 baseColor, float4 normalRoughness, float4 materialSample, float4 subsurface)
{
	SurfaceMaterial material;
	material.BaseColor = saturate(baseColor.rgb);
	material.Metallic = saturate(materialSample.r);
	material.Roughness = saturate(normalRoughness.a);
	material.DielectricF0 = saturate(materialSample.b);
	material.SubsurfaceColor = saturate(subsurface.rgb);
	material.SubsurfaceStrength = saturate(subsurface.a);
	material.DiffuseTransmission = saturate(materialSample.a);
	// The G-buffer stores no blended surface and no thin glass, so what transmits is the outside of a solid.
	material.Opacity = 1.0f;
	material.Transmission = saturate(baseColor.a);
	material.bRefractive = material.Transmission > 0.0f;
	material.Eta = rcp(DielectricInterface::IndexOfRefraction(material.DielectricF0));
	return material;
}

GBufferSurface BuildGBufferSurface(SurfaceMaterial material, float3 normalWorld, float3 positionWorld, float3 rayOriginWorld)
{
	const float3 surfaceToViewer = rayOriginWorld - positionWorld;
	GBufferSurface surface = (GBufferSurface) 0;
	surface.Material = material;
	surface.PositionWorld = positionWorld;
	surface.ViewDistance = length(surfaceToViewer);
	surface.ViewDirectionWorld = surfaceToViewer / surface.ViewDistance;
	surface.NormalWorld = FaceShadingNormalToViewer(SafeNormalize(normalWorld), surface.ViewDirectionWorld);
	surface.bValid = true;
	return surface;
}

// Bound on the error of a position from the depth buffer, along the normal, for the start of a ray. It is far coarser than a
// traced hit point, so it takes the magnitudes of Waechter and Binder 2019, "A Fast and Robust Method for Avoiding
// Self-Intersection" (Ray Tracing Gems, chapter 6): 2^-16 near the origin, growing with the coordinate along the normal. The
// rasterizer also moves vertices to a grid of 1/256 pixel (Direct3D 11.3 functional specification, section 3.4.1).
float GBufferPositionError(float3 positionWorld, float3 normalWorld)
{
	const float depthError = 0x1.0p-16f * max(1.0f, dot(abs(normalWorld), abs(positionWorld)));
	return depthError + ComputePixelSizeWorld(positionWorld) / 256.0f;
}

GBufferSurface LoadGBufferSurface(uint2 pixelCoord)
{
	const float sceneDepth = LoadSceneDepth(pixelCoord);
	if (SceneDepthEncoding::IsSkyDepth(sceneDepth, FarZ))
	{
		return (GBufferSurface) 0;
	}

	const int3 pixel = int3(pixelCoord, 0);
	const float4 normalRoughness = GBufferWorldNormal.Load(pixel);
	const SurfaceMaterial material = DecodeGBufferMaterial(GBufferBaseColor.Load(pixel), normalRoughness, GBufferMaterial.Load(pixel), GBufferSubsurface.Load(pixel));
	const float3 positionWorld = ReconstructGBufferWorldPosition(pixelCoord, sceneDepth);
	return BuildGBufferSurface(material, normalRoughness.xyz, positionWorld, ComputePixelRayOriginWorld(pixelCoord));
}
