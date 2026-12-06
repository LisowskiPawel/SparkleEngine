#pragma once

#include "/Engine/Common/Constants.hlsli"
#include "/Engine/Common/Math.hlsli"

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

		float3 Disney(float3 albedo, float3 subsurfaceColor, float roughness, float NoV, float NoL, float LoH)
		{
			const float f90 = roughness * LoH * LoH;
			const float lightScatter = lerp(1.0f, f90, Pow5(1.0f - NoL));
			const float viewScatter = lerp(1.0f, f90, Pow5(1.0f - NoV));
			const float scatter = lightScatter * viewScatter;
			const float subsurface = 1.25f * (scatter * (1.0f / max(NoL + NoV, EPSILON) - 0.5f) + 0.5f);
			return albedo * subsurfaceColor * INV_PI * subsurface;
		}
	}
}
