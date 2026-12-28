// Screen-space motion of a pixel between frames, and the history pixel that motion leads back to.

#pragma once

#include "/Engine/Geometry/ScreenSpace.hlsli"

namespace MotionVectors
{
	float2 JitterNdcToViewportPixels(float2 jitterNdc)
	{
		return float2(jitterNdc.x, -jitterNdc.y) * (0.5f * ViewportSize);
	}

	// Motion is the unjittered current pixel position minus the previous one, which is how Streamline is told to
	// read it. Pixel positions address the jittered render grid, so the current sample offset comes off first.
	float2 Compute(float2 pixelPosition, float4 previousClipPosition)
	{
		if (HistoryValid == 0u || previousClipPosition.w <= 1.0e-6f)
		{
			return 0.0f.xx;
		}

		const float2 currentPixels = pixelPosition - JitterNdcToViewportPixels(CurrentJitterNdc);
		const float2 previousNdc = previousClipPosition.xy / previousClipPosition.w;
		const float2 previousPixels = (float2(previousNdc.x, -previousNdc.y) * 0.5f + 0.5f) * ViewportSize;
		return currentPixels - previousPixels;
	}

	// History lives on the previous frame's jittered grid while motion excludes jitter, so the change in jitter is
	// added back after the motion is removed.
	bool TryReprojectHistoryPixel(uint2 pixelCoord, Texture2D motionVectors, out int2 historyCoord)
	{
		const float2 motionPixels = motionVectors.Load(int3(pixelCoord, 0)).xy;
		const float2 jitterDeltaPixels = JitterNdcToViewportPixels(PreviousJitterNdc - CurrentJitterNdc);
		historyCoord = int2(floor(float2(pixelCoord) + 0.5f - motionPixels + jitterDeltaPixels));
		return IsPixelInViewport(historyCoord);
	}
}
