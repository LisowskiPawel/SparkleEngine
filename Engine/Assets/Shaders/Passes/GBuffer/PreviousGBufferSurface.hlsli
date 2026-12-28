// The surface a pixel saw in the previous frame, rebuilt from the G-buffer that frame left behind.

#pragma once

#include "/Engine/Passes/GBuffer/GBufferSurface.hlsli"

Texture2D PreviousGBufferBaseColor;
Texture2D PreviousGBufferWorldPixelNormal;
Texture2D PreviousGBufferWorldVertexNormal;
Texture2D PreviousGBufferMaterial;
Texture2D PreviousGBufferSubsurface;
Texture2D PreviousSceneDepth;

// History is only valid while the clip planes stay the same, so the current far plane also marks the previous frame's sky.
GBufferSurface LoadPreviousGBufferSurface(uint2 pixelCoord)
{
	const int3 pixel = int3(pixelCoord, 0);
	const float sceneDepth = PreviousSceneDepth.Load(pixel).r;
	const bool bIsSkyDepth = SceneDepthEncoding::IsSkyDepth(sceneDepth, FarZ);
	if (bIsSkyDepth)
	{
		const GBufferSurface previousGBufferSurface = (GBufferSurface) 0;
		return previousGBufferSurface;
	}

	// The view transform is rigid, so its transposed rotation undoes it.
	const float3x3 viewToWorldRotation = transpose((float3x3) PreviousWorldToViewMatrix);
	const float3 viewSpaceWorldOrigin = PreviousWorldToViewMatrix[3].xyz;
	const float3 viewPosition = PixelToViewPosition(pixelCoord, sceneDepth, PreviousNdcJitter, PreviousViewToClipMatrix);
	const float3 viewRayOrigin = PixelToViewPosition(pixelCoord, 0.0f, PreviousNdcJitter, PreviousViewToClipMatrix);
	const float3 worldPosition = mul(viewPosition - viewSpaceWorldOrigin, viewToWorldRotation);
	const float3 worldRayOrigin = mul(viewRayOrigin - viewSpaceWorldOrigin, viewToWorldRotation);

	return LoadSurfaceAt(
		pixelCoord,
		worldPosition,
		worldRayOrigin,
		PreviousGBufferBaseColor,
		PreviousGBufferWorldPixelNormal,
		PreviousGBufferWorldVertexNormal,
		PreviousGBufferMaterial,
		PreviousGBufferSubsurface);
}
