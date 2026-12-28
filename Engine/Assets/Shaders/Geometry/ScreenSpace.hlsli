// Maps pixels of the render viewport to clip space and to the camera rays through them.

#pragma once

#include "/Engine/Resources/ViewCameraUniformData.hlsli"
#include "/Engine/Resources/ViewTemporalUniformData.hlsli"
#include "/Engine/Resources/ViewUniformData.hlsli"

bool IsPixelInViewport(int2 pixelCoord)
{
	const bool bPixelInViewport = all(pixelCoord >= 0) && all(pixelCoord < int2(ViewportSize));
	return bPixelInViewport;
}

float2 PixelCenterToUnjitteredNdc(uint2 pixelCoord, float2 jitterNdc)
{
	const float2 uv = (float2(pixelCoord) + 0.5f) * ViewportSizeInv;
	const float2 pixelCenterToUnjitteredNdc = float2(uv.x * 2.0f - 1.0f, 1.0f - uv.y * 2.0f) - jitterNdc;
	return pixelCenterToUnjitteredNdc;
}

// The view-space point that a pixel shows at a view depth. The clip-space w of a perspective projection grows with the
// depth and that of an orthographic one is constant, so the camera ray through the pixel starts at depth zero for both:
// in the eye of the first and on the camera plane of the second.
float3 PixelToViewPosition(uint2 pixelCoord, float viewDepth, float2 jitterNdc, float4x4 viewToClip)
{
	const float2 projectionScale = float2(viewToClip[0][0], viewToClip[1][1]);
	const float clipW = viewDepth * viewToClip[2][3] + viewToClip[3][3];
	const float3 pixelToViewPosition = float3(PixelCenterToUnjitteredNdc(pixelCoord, jitterNdc) * clipW / projectionScale, viewDepth);
	return pixelToViewPosition;
}

float3 PixelToViewPosition(uint2 pixelCoord, float viewDepth, float2 jitterNdc)
{
	const float3 pixelToViewPosition = PixelToViewPosition(pixelCoord, viewDepth, jitterNdc, ProjectionMTX);
	return pixelToViewPosition;
}

float3 ComputePixelRayOriginWorld(uint2 pixelCoord)
{
	const float3 originView = PixelToViewPosition(pixelCoord, 0.0f, CurrentJitterNdc);
	const float3 pixelRayOriginWorld = mul(float4(originView, 1.0f), InvViewMTX).xyz;
	return pixelRayOriginWorld;
}

float3 ComputePixelRayDirectionWorld(uint2 pixelCoord)
{
	const float3 start = PixelToViewPosition(pixelCoord, 0.0f, CurrentJitterNdc);
	const float3 end = PixelToViewPosition(pixelCoord, 1.0f, CurrentJitterNdc);
	const float3 directionWorld = mul(end - start, (float3x3) InvViewMTX);
	const float3 pixelRayDirectionWorld = normalize(directionWorld);
	return pixelRayDirectionWorld;
}

// How far a pixel reaches in the world at the depth of a point.
float ComputePixelSizeWorld(float3 positionWorld)
{
	const float clipW = mul(float4(positionWorld, 1.0f), ViewProjMTX).w;
	const float pixelSizeWorld = 2.0f * clipW * ViewportSizeInv.y / ProjectionMTX[1][1];
	return pixelSizeWorld;
}

// The camera ray of a pixel between the clip planes. They lie at view depths, so along the ray they are farther by the
// inverse cosine to the view axis (NVIDIA Falcor, Camera.slang, computeRayPinhole).
RayDesc ComputePixelRay(uint2 pixelCoord)
{
	const float3 directionWorld = ComputePixelRayDirectionWorld(pixelCoord);
	const float projectedDepth = dot(directionWorld, InvViewMTX[2].xyz);
	const float distancePerDepth = rcp(projectedDepth);
	const RayDesc ray = {ComputePixelRayOriginWorld(pixelCoord), NearZ * distancePerDepth, directionWorld, FarZ * distancePerDepth};
	return ray;
}
