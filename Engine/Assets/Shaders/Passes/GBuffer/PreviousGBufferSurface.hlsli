// The surface a pixel saw in the previous frame, rebuilt from the G-buffer that frame left behind.

#pragma once

#include "/Engine/Passes/GBuffer/GBufferSurface.hlsli"

Texture2D PreviousGBufferBaseColor;
Texture2D PreviousGBufferWorldNormal;
Texture2D PreviousGBufferMaterial;
Texture2D PreviousGBufferSubsurface;
Texture2D PreviousSceneDepth;

// History is only valid while the clip planes stay the same, so the current far plane also marks the previous frame's sky.
GBufferSurface LoadPreviousGBufferSurface(uint2 pixelCoord)
{
	const int3 pixel = int3(pixelCoord, 0);
	const float sceneDepth = PreviousSceneDepth.Load(pixel).r;
	if (SceneDepthEncoding::IsSkyDepth(sceneDepth, FarZ))
	{
		return (GBufferSurface) 0;
	}

	const float4 normalRoughness = PreviousGBufferWorldNormal.Load(pixel);
	const SurfaceMaterial material = DecodeGBufferMaterial(PreviousGBufferBaseColor.Load(pixel), normalRoughness, PreviousGBufferMaterial.Load(pixel), PreviousGBufferSubsurface.Load(pixel));

	// The view transform is rigid, so its transposed rotation undoes it.
	const float3x3 viewToWorldRotation = transpose((float3x3) PreviousWorldToViewMatrix);
	const float3 worldOriginView = PreviousWorldToViewMatrix[3].xyz;
	const float3 positionView = PixelToViewPosition(pixelCoord, sceneDepth, PreviousJitterNdc, PreviousViewToClipMatrix);
	const float3 rayOriginView = PixelToViewPosition(pixelCoord, 0.0f, PreviousJitterNdc, PreviousViewToClipMatrix);
	const float3 positionWorld = mul(positionView - worldOriginView, viewToWorldRotation);
	const float3 rayOriginWorld = mul(rayOriginView - worldOriginView, viewToWorldRotation);
	return BuildGBufferSurface(material, normalRoughness.xyz, positionWorld, rayOriginWorld);
}
