#pragma once

#include "/Engine/Resources/ViewUniformData.hlsli"
#include "/Engine/Resources/ViewTemporalUniformData.hlsli"
#include "/Engine/Geometry/ScreenSpace.hlsli"

namespace MotionVectors
{
	float2 JitterNdcToViewportPixels(float2 jitterNdc)
	{
		return float2(jitterNdc.x, -jitterNdc.y) * (0.5f * ViewportSize);
	}

	// Pixel positions address the jittered render grid. Motion vectors are declared
	// unjittered to Streamline, so remove the current sample offset explicitly
	// instead of relying on a second copy of the current clip position.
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

	// Reservoir history lives on jittered pixel grids while motion excludes jitter.
	// Move from the current grid to the previous grid after applying geometric motion.
	bool TryReprojectHistoryPixel(uint2 pixelCoord, Texture2D motionVectors, out int2 historyCoord)
	{
		const float2 motionPixels = motionVectors.Load(int3(pixelCoord, 0)).xy;
		const float2 jitterDeltaPixels = JitterNdcToViewportPixels(PreviousJitterNdc - CurrentJitterNdc);
		historyCoord = int2(floor(float2(pixelCoord) + 0.5f - motionPixels + jitterDeltaPixels));
		return IsPixelInViewport(historyCoord);
	}
}
