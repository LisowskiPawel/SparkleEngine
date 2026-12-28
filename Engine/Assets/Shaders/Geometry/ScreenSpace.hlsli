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

float2 PixelCenterToUnjitteredNdc(uint2 pixelCoord, float2 ndcJitter)
{
	const float2 uv = (float2(pixelCoord) + 0.5f) * ViewportSizeInv;
	const float2 pixelCenterToUnjitteredNdc = float2(uv.x * 2.0f - 1.0f, 1.0f - uv.y * 2.0f) - ndcJitter;
	return pixelCenterToUnjitteredNdc;
}

// The view-space point that a pixel shows at a view depth. The clip-space w of a perspective projection grows with the
// depth and that of an orthographic one is constant, so the camera ray through the pixel starts at depth zero for both:
// in the eye of the first and on the camera plane of the second.
float3 PixelToViewPosition(uint2 pixelCoord, float viewDepth, float2 ndcJitter, float4x4 viewToClipMatrix)
{
	const float2 projectionScale = float2(viewToClipMatrix[0][0], viewToClipMatrix[1][1]);
	const float clipW = viewDepth * viewToClipMatrix[2][3] + viewToClipMatrix[3][3];
	const float3 pixelToViewPosition = float3(PixelCenterToUnjitteredNdc(pixelCoord, ndcJitter) * clipW / projectionScale, viewDepth);
	return pixelToViewPosition;
}

float3 PixelToViewPosition(uint2 pixelCoord, float viewDepth, float2 ndcJitter)
{
	const float3 pixelToViewPosition = PixelToViewPosition(pixelCoord, viewDepth, ndcJitter, ViewToClipMatrix);
	return pixelToViewPosition;
}

float3 ComputeWorldPixelRayOrigin(uint2 pixelCoord)
{
	const float3 viewRayOrigin = PixelToViewPosition(pixelCoord, 0.0f, CurrentNdcJitter);
	const float3 worldPixelRayOrigin = mul(float4(viewRayOrigin, 1.0f), ViewToWorldMatrix).xyz;
	return worldPixelRayOrigin;
}

float3 ComputeWorldPixelRayDirection(uint2 pixelCoord)
{
	const float3 start = PixelToViewPosition(pixelCoord, 0.0f, CurrentNdcJitter);
	const float3 end = PixelToViewPosition(pixelCoord, 1.0f, CurrentNdcJitter);
	const float3 worldDirection = mul(end - start, (float3x3) ViewToWorldMatrix);
	const float3 worldPixelRayDirection = normalize(worldDirection);
	return worldPixelRayDirection;
}

// How far a pixel reaches in the world at the depth of a point.
float ComputeWorldPixelSize(float3 worldPosition)
{
	const float clipW = mul(float4(worldPosition, 1.0f), WorldToClipMatrix).w;
	const float worldPixelSize = 2.0f * clipW * ViewportSizeInv.y / ViewToClipMatrix[1][1];
	return worldPixelSize;
}

// The camera ray of a pixel between the clip planes. They lie at view depths, so along the ray they are farther by the
// inverse cosine to the view axis (NVIDIA Falcor, Camera.slang, computeRayPinhole).
RayDesc ComputePixelRay(uint2 pixelCoord)
{
	const float3 worldDirection = ComputeWorldPixelRayDirection(pixelCoord);
	const float projectedDepth = dot(worldDirection, ViewToWorldMatrix[2].xyz);
	const float distancePerDepth = rcp(projectedDepth);
	const RayDesc ray = {ComputeWorldPixelRayOrigin(pixelCoord), NearZ * distancePerDepth, worldDirection, FarZ * distancePerDepth};
	return ray;
}
