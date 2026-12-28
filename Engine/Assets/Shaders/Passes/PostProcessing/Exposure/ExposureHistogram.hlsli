// The luminance histogram that exposure metering bins the scene into, and the trimmed average it resolves to.

#pragma once

#include "/Engine/Display/Exposure.hlsli"

namespace ExposureHistogram
{
	static const uint BinCount = 512u;
	static const float MinimumLogLuminance = -16.0f;
	static const float MaximumLogLuminance = 16.0f;

	// Unreal's defaults, AutoExposureLowPercent and AutoExposureHighPercent: the extremes do not set the exposure.
	static const float LowPercentile = 0.1f;
	static const float HighPercentile = 0.9f;

	uint FindBin(float luminance)
	{
		const bool bNonPositiveLuminance = luminance <= 0.0f;
		if (bNonPositiveLuminance)
		{
			return 0u;
		}

		const float normalized = saturate((log2(luminance) - MinimumLogLuminance) / (MaximumLogLuminance - MinimumLogLuminance));
		const uint bin = 1u + min(uint(normalized * float(BinCount - 1u)), BinCount - 2u);
		return bin;
	}

	float BinLuminance(uint bin)
	{
		const bool bBlackBin = bin == 0u;
		if (bBlackBin)
		{
			return 0.0f;
		}

		const float normalized = (float(bin - 1u) + 0.5f) / float(BinCount - 1u);
		const float logLuminance = lerp(MinimumLogLuminance, MaximumLogLuminance, normalized);
		const float binLuminance = exp2(logLuminance);
		return binLuminance;
	}

	uint CountSamples(StructuredBuffer<uint> histogramCounts)
	{
		uint sampleCount = 0u;
		[loop]
		for (uint bin = 0u; bin < BinCount; ++bin)
		{
			sampleCount += histogramCounts[bin];
		}

		return sampleCount;
	}

	float ResolveAverageLuminance(StructuredBuffer<uint> histogramCounts, uint sampleCount)
	{
		const float lowCount = float(sampleCount) * LowPercentile;
		const float highCount = float(sampleCount) * HighPercentile;
		float cumulativeCount = 0.0f;
		float weightedLuminance = 0.0f;
		float retainedCount = 0.0f;

		[loop]
		for (uint bin = 0u; bin < BinCount; ++bin)
		{
			const float nextCount = cumulativeCount + float(histogramCounts[bin]);
			const float retainedBegin = max(cumulativeCount, lowCount);
			const float retainedEnd = min(nextCount, highCount);
			const float weight = max(retainedEnd - retainedBegin, 0.0f);

			weightedLuminance += BinLuminance(bin) * weight;
			retainedCount += weight;
			cumulativeCount = nextCount;
		}

		const float averageLuminance = max(weightedLuminance / max(retainedCount, 1.0e-4f), Exposure::MinimumMeteredLuminance);
		return averageLuminance;
	}
}
