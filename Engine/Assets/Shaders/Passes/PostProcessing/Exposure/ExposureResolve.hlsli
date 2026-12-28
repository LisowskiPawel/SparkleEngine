// Turns metered luminance into the exposure of the frame, adapting it over time.

#pragma once

#include "/Engine/Display/Exposure.hlsli"
#include "/Engine/Resources/FrameUniformData.hlsli"

float ClampExposure(float exposure)
{
	const float minimumExposure = Exposure::FromEv100(MaximumEv100);
	const float maximumExposure = Exposure::FromEv100(MinimumEv100);
	const float clampExposure = clamp(exposure, minimumExposure, maximumExposure);
	return clampExposure;
}

// Scales the log-average scene luminance to the target key (Reinhard et al. 2002, equations 1 and 2).
float ComputeTargetExposure(float averageLuminance)
{
	const float compensation = exp2(ExposureCompensation);
	const bool bIsExposureModeManual = ExposureMode == Exposure::ExposureModeManual;
	if (bIsExposureModeManual)
	{
		const float targetExposure = Exposure::FromEv100(ManualEv100) * compensation;
		return targetExposure;
	}

	const float resolvedTargetExposure = ClampExposure(ExposureTargetLuminance / averageLuminance * compensation);
	return resolvedTargetExposure;
}

// Eye adaptation is exponential in EV so brightening and darkening are perceptually even.
float AdaptExposure(float previousExposure, float targetExposure)
{
	const float adaptationSpeed = targetExposure > previousExposure ? ExposureAdaptationSpeedUp : ExposureAdaptationSpeedDown;
	const float adaptation = 1.0f - exp(-DeltaTimeSeconds * adaptationSpeed);

	const float targetLogExposure = log2(targetExposure);
	const float previousLogExposure = log2(previousExposure);
	const float adaptedLogExposure = lerp(previousLogExposure, targetLogExposure, adaptation);
	const float adaptExposure = exp2(adaptedLogExposure);
	return adaptExposure;
}

float4 ResolveExposurePayload(float meteredLuminance, float4 previousPayload)
{
	const float averageLuminance = max(meteredLuminance, Exposure::MinimumMeteredLuminance);
	const bool bSameMode = ExposureHistoryValid != 0u && previousPayload.a == float(ExposureMode);
	const bool bHistoryUsable = bSameMode && previousPayload.r > 0.0f;
	float targetExposure = ComputeTargetExposure(averageLuminance);
	float exposure = targetExposure;

	const bool bIsExposureModeAutomatic = ExposureMode == Exposure::ExposureModeAutomatic;
	if (bIsExposureModeAutomatic)
	{
		// An invalid HDR frame cannot drive adaptation; the first frame uses neutral exposure.
		const bool bNoMeteredLight = meteredLuminance <= 0.0f;
		if (bNoMeteredLight)
		{
			targetExposure = ClampExposure(bHistoryUsable ? previousPayload.r : 1.0f);
		}

		exposure = targetExposure;
		if (bHistoryUsable)
		{
			const float adapted = AdaptExposure(previousPayload.r, targetExposure);
			exposure = ClampExposure(adapted);
		}
	}

	const float4 exposurePayload = float4(exposure, averageLuminance, targetExposure, float(ExposureMode));
	return exposurePayload;
}
