// Screen-space motion of a pixel between frames, and the history pixel that motion leads back to.

#pragma once

#include "/Engine/Geometry/ScreenSpace.hlsli"

namespace MotionVectors
{
	float2 NdcJitterToViewportPixels(float2 ndcJitter)
	{
		const float2 ndcJitterToViewportPixels = float2(ndcJitter.x, -ndcJitter.y) * (0.5f * ViewportSize);
		return ndcJitterToViewportPixels;
	}

	// Motion is the unjittered current pixel position minus the previous one, which is how Streamline is told to
	// read it. Pixel positions address the jittered render grid, so the current sample offset comes off first.
	float2 Compute(float2 pixelPosition, float4 previousClipPosition)
	{
		const bool bHistoryUnavailable = HistoryValid == 0u || previousClipPosition.w <= 1.0e-6f;
		if (bHistoryUnavailable)
		{
			return 0.0f.xx;
		}

		const float2 currentPixels = pixelPosition - NdcJitterToViewportPixels(CurrentNdcJitter);
		const float2 previousNdc = previousClipPosition.xy / previousClipPosition.w;
		const float2 previousPixels = (float2(previousNdc.x, -previousNdc.y) * 0.5f + 0.5f) * ViewportSize;
		const float2 result = currentPixels - previousPixels;
		return result;
	}

	// History lives on the previous frame's jittered grid while motion excludes jitter, so the change in jitter is
	// added back after the motion is removed.
	bool TryReprojectHistoryPixel(uint2 pixelCoord, Texture2D motionVectors, out int2 historyCoord)
	{
		const float2 motionPixels = motionVectors.Load(int3(pixelCoord, 0)).xy;
		const float2 jitterDeltaPixels = NdcJitterToViewportPixels(PreviousNdcJitter - CurrentNdcJitter);
		const float2 previousPixel = floor(float2(pixelCoord) + 0.5f - motionPixels + jitterDeltaPixels);
		historyCoord = int2(previousPixel);
		const bool bReprojectHistoryPixel = IsPixelInViewport(historyCoord);
		return bReprojectHistoryPixel;
	}
}
