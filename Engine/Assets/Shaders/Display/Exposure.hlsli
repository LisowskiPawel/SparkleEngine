#pragma once

#include "/Engine/Common/Color.hlsli"

namespace Exposure
{
	static const uint ExposureModeManual = 0u;
	static const uint ExposureModeAutomatic = 1u;
	static const float MinimumMeteredLuminance = 1.0e-4f;

	// Pixels that are not finite contribute no sample.
	bool TryMeasureLuminance(float3 linearHdrColor, out float luminance)
	{
		luminance = CommonColor::LuminanceRec709(CommonColor::ClampPositive(linearHdrColor));
		return all(isfinite(linearHdrColor));
	}
}
