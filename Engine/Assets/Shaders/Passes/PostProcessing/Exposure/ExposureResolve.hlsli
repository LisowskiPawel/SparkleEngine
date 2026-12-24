#pragma once

#include "/Engine/Display/Exposure.hlsli"
#include "/Engine/Resources/FrameUniformData.hlsli"

float ComputeTargetExposure(float averageLuminance)
{
	const float exposure = ExposureMode == Exposure::ExposureModeManual ? ManualExposure : ExposureTargetLuminance / averageLuminance;
	return clamp(exposure * exp2(ExposureCompensation), ExposureMin, ExposureMax);
}

// Eye adaptation is exponential in EV so brightening and darkening are perceptually even.
float AdaptExposure(float previousExposure, float targetExposure)
{
	const float adaptationSpeed = targetExposure > previousExposure ? ExposureAdaptationSpeedUp : ExposureAdaptationSpeedDown;
	const float adaptation = saturate(1.0f - exp(-DeltaTimeSeconds * adaptationSpeed));
	return exp2(lerp(log2(previousExposure), log2(max(targetExposure, 1.0e-20f)), adaptation));
}

float4 ResolveExposurePayload(float2 moments, float4 previousPayload)
{
	const float averageLuminance = max(exp(moments.x / max(moments.y, 1.0f)), Exposure::MinimumMeteredLuminance);
	const bool bSameMode = ExposureHistoryValid != 0u && previousPayload.a == float(ExposureMode);
	const bool bHistoryUsable = bSameMode && previousPayload.r > 0.0f;
	float targetExposure = ComputeTargetExposure(averageLuminance);
	float exposure = targetExposure;

	if (ExposureMode == Exposure::ExposureModeAutomatic)
	{
		// An invalid HDR frame cannot drive adaptation; the first frame uses neutral exposure.
		if (moments.y <= 0.0f)
		{
			targetExposure = clamp(bHistoryUsable ? previousPayload.r : 1.0f, ExposureMin, ExposureMax);
		}
		exposure = bHistoryUsable ? clamp(AdaptExposure(previousPayload.r, targetExposure), ExposureMin, ExposureMax) : targetExposure;
	}
	return float4(exposure, averageLuminance, targetExposure, float(ExposureMode));
}
