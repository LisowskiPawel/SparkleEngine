// Colour measures and encodings every pass shares: Rec. 709 luminance and the sRGB transfer function.

#pragma once

namespace CommonColor
{
	// ITU-R BT.709 luma coefficients, which are the luminance of its linear primaries.
	static const float3 Rec709LuminanceWeights = float3(0.2126f, 0.7152f, 0.0722f);

	float3 ClampPositive(float3 color)
	{
		const float3 clampPositive = max(color, 0.0f.xxx);
		return clampPositive;
	}

	float LuminanceRec709(float3 linearRgb)
	{
		const float luminanceRec709 = dot(linearRgb, Rec709LuminanceWeights);
		return luminanceRec709;
	}

	// IEC 61966-2-1 opto-electronic transfer function.
	float3 EncodeSrgb(float3 linearColor)
	{
		const float3 color = saturate(linearColor);
		const float3 low = color * 12.92f;
		const float3 high = 1.055f * pow(color, 1.0f.xxx / 2.4f.xxx) - 0.055f.xxx;
		const float3 highRangeWeight = step(0.0031308f.xxx, color);
		const float3 encodeSrgb = lerp(low, high, highRangeWeight);
		return encodeSrgb;
	}
}
