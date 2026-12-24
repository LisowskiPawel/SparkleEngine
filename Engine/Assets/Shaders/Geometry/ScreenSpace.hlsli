#pragma once

#include "/Engine/Resources/ViewUniformData.hlsli"
#include "/Engine/Resources/ViewCameraUniformData.hlsli"
#include "/Engine/Resources/ViewTemporalUniformData.hlsli"

bool IsPixelInViewport(int2 pixelCoord)
{
	return all(pixelCoord >= 0) && all(pixelCoord < int2(ViewportSize));
}

float2 PixelCenterToUnjitteredNdc(uint2 pixelCoord)
{
	const float2 uv = (float2(pixelCoord) + 0.5f) * ViewportSizeInv;
	return float2(uv.x * 2.0f - 1.0f, 1.0f - uv.y * 2.0f) - CurrentJitterNdc;
}

float3 ComputeSkyViewDirectionWorld(uint2 pixelCoord)
{
	const float4 positionClip = float4(PixelCenterToUnjitteredNdc(pixelCoord), 1.0f, 1.0f);
	const float4 positionView = mul(positionClip, InvProjectionMTX);
	const float3 viewDirection = positionView.xyz / max(positionView.w, 1.0e-6f);
	return normalize(mul(float4(viewDirection, 0.0f), InvViewMTX).xyz);
}
