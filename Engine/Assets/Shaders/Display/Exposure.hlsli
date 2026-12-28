// How scene luminance is metered for exposure, shared by the metering and adaptation passes.

#pragma once

#include "/Engine/Common/Color.hlsli"
#include "/Engine/Common/Constants.hlsli"

namespace Exposure
{
	static const uint ExposureModeManual = 0u;
	static const uint ExposureModeAutomatic = 1u;
	static const float MinimumMeteredLuminance = 1.0e-4f;

	// The exposure that maps the luminance saturating a camera at this exposure value, 1.2 * 2^EV100, to one
	// (Lagarde and de Rousiers 2014, "Moving Frostbite to Physically Based Rendering", "Exposure").
	float FromEv100(float ev100)
	{
		const float fromEv100 = LUMINOUS_EFFICACY / (1.2f * exp2(ev100));
		return fromEv100;
	}

	// Pixels that are not finite contribute no sample.
	bool TryMeasureLuminance(float3 linearHdrColor, out float luminance)
	{
		const float3 positiveColor = CommonColor::ClampPositive(linearHdrColor);
		luminance = CommonColor::LuminanceRec709(positiveColor);
		const bool3 bFiniteChannels = isfinite(linearHdrColor);
		const bool bMeasureLuminance = all(bFiniteChannels);
		return bMeasureLuminance;
	}
}
