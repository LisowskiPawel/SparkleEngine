#pragma once

#include "/Engine/Common/Constants.hlsli"

namespace BRDF
{
	namespace Subsurface
	{
		float3 WrapLighting(float3 albedo, float3 subsurfaceColor, float NoL, float wrap)
		{
			const float scatterWidth = saturate((NoL + wrap) / (1.0f + wrap));
			return albedo * subsurfaceColor * scatterWidth * INV_PI;
		}
	}
}
