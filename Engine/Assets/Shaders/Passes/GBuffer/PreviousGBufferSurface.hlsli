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

	const float4 normalRoughness = PreviousGBufferWorldPixelNormal.Load(pixel);
	const float4 encodedNormals = PreviousGBufferWorldVertexNormal.Load(pixel);
	const float4 materialSample = PreviousGBufferMaterial.Load(pixel);
	const float4 baseColor = PreviousGBufferBaseColor.Load(pixel);
	const float4 subsurface = PreviousGBufferSubsurface.Load(pixel);
	const SurfaceMaterial material = DecodeGBufferMaterial(baseColor, normalRoughness, materialSample, subsurface);

	// The view transform is rigid, so its transposed rotation undoes it.
	const float3x3 viewToWorldRotation = transpose((float3x3) PreviousWorldToViewMatrix);
	const float3 worldOriginView = PreviousWorldToViewMatrix[3].xyz;
	const float3 positionView = PixelToViewPosition(pixelCoord, sceneDepth, PreviousJitterNdc, PreviousViewToClipMatrix);
	const float3 rayOriginView = PixelToViewPosition(pixelCoord, 0.0f, PreviousJitterNdc, PreviousViewToClipMatrix);
	const float3 positionWorld = mul(positionView - worldOriginView, viewToWorldRotation);
	const float3 rayOriginWorld = mul(rayOriginView - worldOriginView, viewToWorldRotation);
	const GBufferSurface resolvedPreviousGBufferSurface = BuildGBufferSurface(material, normalRoughness.xyz, encodedNormals, positionWorld, rayOriginWorld);
	return resolvedPreviousGBufferSurface;
}
