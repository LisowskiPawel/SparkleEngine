#pragma once

#include "/Engine/Common/Constants.hlsli"

namespace BRDF
{
	namespace Subsurface
	{
		float3 WrapLighting(float3 albedo, float3 subsurfaceColor, float NoL, float wrap)
		{
			if (wrap <= 0.0f)
			{
				return 0.0f.xxx;
			}

			const float wrappedNoL = (NoL + wrap) / (1.0f + wrap);
			const float scatterWidth = saturate(wrappedNoL);
			return albedo * subsurfaceColor * scatterWidth * INV_PI;
		}
	}
}
