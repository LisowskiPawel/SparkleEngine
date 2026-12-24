#pragma once

#include "/Engine/Common/Math.hlsli"
#include "/Engine/Geometry/ScreenSpace.hlsli"
#include "/Engine/Material/SurfaceMaterial.hlsli"
#include "/Engine/Passes/GBuffer/SceneDepthUtils.hlsli"
#include "/Engine/Resources/ViewCameraUniformData.hlsli"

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

SurfaceMaterial LoadGBufferMaterial(uint2 pixelCoord)
{
	const int3 pixel = int3(pixelCoord, 0);
	const float4 materialSample = saturate(GBufferMaterial.Load(pixel));
	const float4 subsurfaceSample = saturate(GBufferSubsurface.Load(pixel));

	SurfaceMaterial material;
	material.BaseColor = saturate(GBufferBaseColor.Load(pixel).rgb);
	material.Metallic = materialSample.r;
	material.Roughness = materialSample.g;
	material.DielectricF0 = materialSample.a;
	material.SubsurfaceColor = subsurfaceSample.rgb;
	material.SubsurfaceStrength = subsurfaceSample.a;
	return material;
}

float3 ReconstructGBufferWorldPosition(uint2 pixelCoord, float sceneDepth)
{
	const float2 ndc = PixelCenterToUnjitteredNdc(pixelCoord);
	const float deviceZ = SceneDepthUtils::DeviceZFromLinearDepth(sceneDepth, NearZ);
	const float4 positionView = mul(float4(ndc, deviceZ, 1.0f), InvProjectionMTX);
	const float4 positionWorld = mul(float4(positionView.xyz / positionView.w, 1.0f), InvViewMTX);
	return positionWorld.xyz / positionWorld.w;
}

GBufferSurface LoadGBufferSurface(uint2 pixelCoord)
{
	GBufferSurface surface = (GBufferSurface) 0;
	const float sceneDepth = LoadSceneDepth(pixelCoord);
	if (SceneDepthUtils::IsSkyDepth(sceneDepth, FarZ))
	{
		return surface;
	}

	surface.Material = LoadGBufferMaterial(pixelCoord);
	surface.NormalWorld = LoadGBufferNormal(pixelCoord);
	surface.PositionWorld = ReconstructGBufferWorldPosition(pixelCoord, sceneDepth);
	const float3 surfaceToCamera = Position - surface.PositionWorld;
	surface.ViewDistance = length(surfaceToCamera);
	surface.ViewDirectionWorld = surfaceToCamera / surface.ViewDistance;
	surface.bValid = true;
	return surface;
}
