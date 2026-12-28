// Reduces the luminance histogram to the average luminance that exposure adapts to.

#include "/Engine/Passes/PostProcessing/Exposure/ExposureHistogram.hlsli"

StructuredBuffer<uint> HistogramCounts;

RWTexture2D<float> AverageLuminanceOutput;

[numthreads(1, 1, 1)]
void main(uint3 dispatchThreadId : SV_DispatchThreadID)
{
	const uint sampleCount = ExposureHistogram::CountSamples(HistogramCounts);
	AverageLuminanceOutput[uint2(0u, 0u)] = sampleCount != 0u ? ExposureHistogram::ResolveAverageLuminance(HistogramCounts, sampleCount) : 0.0f;
}
