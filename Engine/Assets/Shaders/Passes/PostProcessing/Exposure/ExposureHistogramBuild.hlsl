// Counts the scene's pixels into the luminance histogram.

#include "/Engine/Passes/PostProcessing/Exposure/ExposureHistogram.hlsli"

RWStructuredBuffer<uint> HistogramCounts;

Texture2D SceneColor;
groupshared uint LocalHistogram[ExposureHistogram::BinCount];

[numthreads(16, 16, 1)]
void main(uint3 groupId : SV_GroupID, uint3 groupThreadId : SV_GroupThreadID)
{
	const uint threadIndex = groupThreadId.y * 16u + groupThreadId.x;
	LocalHistogram[threadIndex] = 0u;
	LocalHistogram[threadIndex + 256u] = 0u;
	GroupMemoryBarrierWithGroupSync();

	uint2 extent;
	SceneColor.GetDimensions(extent.x, extent.y);
	const uint2 pixel = groupId.xy * 16u + groupThreadId.xy;
	float luminance;
	const bool bLuminanceMeasured = all(pixel < extent) && Exposure::TryMeasureLuminance(SceneColor[pixel].rgb, luminance);
	if (bLuminanceMeasured)
	{
		InterlockedAdd(LocalHistogram[ExposureHistogram::FindBin(luminance)], 1u);
	}

	GroupMemoryBarrierWithGroupSync();

	[unroll(2)]
	for (uint bin = threadIndex; bin < ExposureHistogram::BinCount; bin += 256u)
	{
		const bool bPopulatedBin = LocalHistogram[bin] != 0u;
		if (bPopulatedBin)
		{
			InterlockedAdd(HistogramCounts[bin], LocalHistogram[bin]);
		}
	}
}
